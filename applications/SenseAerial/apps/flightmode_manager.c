#include "flightmode_manager.h"
#include "string.h"
#include "uorb.h"
#include "hrtimer.h"
#include "lsh.h"
#include "events.h"

static struct flight_mode_s *flight_mode_supported[FLIGHTMODE_NUM_MAX] = {NULL};
static struct flight_mode_s *flight_mode_current = NULL;
static struct flight_mode_s *flight_mode_last = NULL;
static struct controller_mode_s flight_mode_controller_mode;
static struct controller_setpoint_s flight_mode_setpoint;
static struct flight_mode_data_s flight_mode_data;

static char flight_mode_new_mode_name[LT_MAX_OBJ_NAME_LEN];
static bool flight_mode_new_mode_need_switch;
static mutex_t flightmode_new_mode_switch_mutex;

/* Forward declarations */
static int  flightmode_unregister(struct flight_mode_s *mode);
static void flightmode_get_controller_mode(struct controller_mode_s *mode);
static void flightmode_get_setpoint(struct controller_setpoint_s *sp);
static int  flightmode_switch_mode(void);
static void flightmode_init(void);
static void flightmode_thread(void *argv);

int flightmode_register(struct flight_mode_s *mode, char *name)  // cppcheck-suppress misra-c2012-8.7
{
    int ret = -1;
    int i;
    int name_len;

    name_len = strlen(name);

    if (name_len > LT_MAX_OBJ_NAME_LEN) {
        ret = -2;
    } else {
        lt_enter_critical();
        for (i = 0; i < FLIGHTMODE_NUM_MAX; i++) {
            if (flight_mode_supported[i] == NULL) {
                (void)memset(mode->name, 0x00, LT_MAX_OBJ_NAME_LEN);
                (void)memcpy(mode->name, name, (size_t)name_len);
                flight_mode_supported[i] = mode;
                ret = 0;
                break;
            }
        }
        lt_exit_critical();
    }
    return ret;
}

static int flightmode_unregister(struct flight_mode_s *mode)
{
    int ret = -1;
    int i;

    lt_enter_critical();
    for (i = 0; i < FLIGHTMODE_NUM_MAX; i++) {
        if (flight_mode_supported[i] == mode) {
            flight_mode_supported[i] = NULL;
            ret = 0;
            break;
        }
    }
    lt_exit_critical();
    return ret;
}

void flightmode_get_current(char *mode)  // cppcheck-suppress misra-c2012-8.7
{
    if (flight_mode_current != NULL) {
        (void)strcpy(mode, flight_mode_current->name);
    }
}

void flightmode_get_last(char *mode)  // cppcheck-suppress misra-c2012-8.7
{
    if (flight_mode_current != NULL) {
        (void)strcpy(mode, flight_mode_last->name);
    }
}

void flightmode_set_controller_mode(struct controller_mode_s *mode)  // cppcheck-suppress misra-c2012-8.7
{
    (void)memcpy(&flight_mode_controller_mode, mode, sizeof(flight_mode_controller_mode));
}

void flightmode_set_setpoint(struct controller_setpoint_s *sp)  // cppcheck-suppress misra-c2012-8.7
{
    (void)memcpy(&flight_mode_setpoint, sp, sizeof(flight_mode_setpoint));
}

static void flightmode_get_controller_mode(struct controller_mode_s *mode)
{
    (void)memcpy(mode, &flight_mode_controller_mode, sizeof(flight_mode_controller_mode));
}

static void flightmode_get_setpoint(struct controller_setpoint_s *sp)
{
    (void)memcpy(sp, &flight_mode_setpoint, sizeof(flight_mode_setpoint));
}

void flightmode_get_data(struct flight_mode_data_s *dat)  // cppcheck-suppress misra-c2012-8.7
{
    (void)memcpy(dat, &flight_mode_data, sizeof(flight_mode_data));
}

void flightmode_reset_att_controller(void)  // cppcheck-suppress misra-c2012-8.7
{  // cppcheck-suppress misra-c2012-7.4
    char event_name[] = "CTRL ATT RESET";  // cppcheck-suppress misra-c2012-7.4
    (void)event_send(event_name, 0);
}

void flightmode_reset_throttle(float thr)  // cppcheck-suppress misra-c2012-8.7
{  // cppcheck-suppress misra-c2012-7.4
    char event_name[] = "CTRL THR RESET";  // cppcheck-suppress misra-c2012-7.4
    (void)event_send(event_name, (int)thr);
}

void flightmode_reset_pos_controller(void)  // cppcheck-suppress misra-c2012-8.7
{  // cppcheck-suppress misra-c2012-7.4
    char event_name[] = "CTRL POS RESET";  // cppcheck-suppress misra-c2012-7.4
    (void)event_send(event_name, 0);
}

int flightmode_set(char *mode_name)
{
    int ret = -8;
    int name_len;

    if (lt_mutex_take(flightmode_new_mode_switch_mutex, 1000) == LT_OK) {
        name_len = strlen(mode_name);

        if (name_len > LT_MAX_OBJ_NAME_LEN) {
            ret = -1;
        } else {
            flight_mode_new_mode_need_switch = true;
            (void)memset(flight_mode_new_mode_name, 0x00, LT_MAX_OBJ_NAME_LEN);
            (void)memcpy(flight_mode_new_mode_name, mode_name, (size_t)name_len);
            ret = 0;
        }

        (void)lt_mutex_release(flightmode_new_mode_switch_mutex);
    }
    return ret;
}

static int flightmode_switch_mode(void)
{
    int ret = -8;
    int i;
    struct flight_mode_s *new_mode = NULL;

    if (lt_mutex_take(flightmode_new_mode_switch_mutex, 1000) != LT_OK) {
        ret = -8;
    } else {
        do {  // cppcheck-suppress misra-c2012-15.4
            if (flight_mode_new_mode_need_switch != true) {
                ret = 0;
                break;
            }

            flight_mode_new_mode_need_switch = false;

            if (flight_mode_current != NULL) {
                if (strcmp(flight_mode_new_mode_name, flight_mode_current->name) == 0) {
                    ret = -2;
                    break;
                }
            }

            for (i = 0; i < FLIGHTMODE_NUM_MAX; i++) {
                if (flight_mode_supported[i] == NULL) {
                    continue;
                }

                if (strcmp(flight_mode_new_mode_name, flight_mode_supported[i]->name) == 0) {
                    new_mode = flight_mode_supported[i];
                    break;
                }
            }

            if (new_mode == NULL) {
                ret = -3;
                break;
            }

            if (new_mode->inited != true) {
                if (new_mode->init == NULL) {
                    ret = -4;
                    break;
                }

                ret = new_mode->init();
                if (ret != 0) {
                    ret = -5;
                    break;
                }
                new_mode->inited = true;
            }

            if ((new_mode->enter == NULL) || (new_mode->update == NULL)) {
                ret = -6;
                break;
            }

            ret = new_mode->enter();
            if (ret != 0) {
                ret = -7;
                break;
            }

            if (flight_mode_current == NULL) {
                flight_mode_current = new_mode;
            } else {
                if (flight_mode_current->leave != NULL) {
                    (void)flight_mode_current->leave();
                }
                flight_mode_last = flight_mode_current;
                flight_mode_current = new_mode;
            }
            ret = 1;
        } while (0); /* cppcheck-suppress misra-c2012-15.4 */

        (void)lt_mutex_release(flightmode_new_mode_switch_mutex);
    }
    return ret;
}

void stop_mode_register(void);
void attitude_mode_register(void);
void altitude_mode_register(void);
void takeoff_mode_register(void);
void velctl_mode_register(void);
void posctl_mode_register(void);
void auto_mode_register(void);
void land_mode_register(void);

static void flightmode_init(void)
{
    stop_mode_register();
    altitude_mode_register();
    attitude_mode_register();
    takeoff_mode_register();
    velctl_mode_register();
    posctl_mode_register();
    auto_mode_register();
    land_mode_register();
}

static void flightmode_thread(void *argv)
{
    uint64_t last;
    uint64_t now;
    uint64_t delta_us;
    int result_mode_switch;
    float dt;
    mutex_t flightmode_mutex;
    orb_topic_t fmode_control_setpoint_id;
    orb_topic_t fmode_control_mode_id;
    orb_id_t fmode_manual_id;
    orb_id_t fmode_att_id;
    orb_id_t fmode_local_pos_id;
    orb_id_t fmode_system_id;
    orb_id_t fmode_ex_pos_sp_id;

    (void)argv;

    {  // cppcheck-suppress misra-c2012-7.4
        char name_buf[] = "fmode_setpoint";  // cppcheck-suppress misra-c2012-7.4
        fmode_control_setpoint_id = orb_advertise(name_buf, sizeof(struct controller_setpoint_s));
    }
    {  // cppcheck-suppress misra-c2012-7.4
        char name_buf[] = "control_mode";  // cppcheck-suppress misra-c2012-7.4
        fmode_control_mode_id = orb_advertise(name_buf, sizeof(struct controller_mode_s));
    }
    {  // cppcheck-suppress misra-c2012-7.4
        char name_buf[] = "manual";  // cppcheck-suppress misra-c2012-7.4
        fmode_manual_id = orb_subscribe(name_buf);
    }
    {  // cppcheck-suppress misra-c2012-7.4
        char name_buf[] = "attitude";  // cppcheck-suppress misra-c2012-7.4
        fmode_att_id = orb_subscribe(name_buf);
    }
    {  // cppcheck-suppress misra-c2012-7.4
        char name_buf[] = "local_pos";  // cppcheck-suppress misra-c2012-7.4
        fmode_local_pos_id = orb_subscribe(name_buf);
    }
    {  // cppcheck-suppress misra-c2012-7.4
        char name_buf[] = "system";  // cppcheck-suppress misra-c2012-7.4
        fmode_system_id = orb_subscribe(name_buf);
    }
    {  // cppcheck-suppress misra-c2012-7.4
        char name_buf[] = "EX_POS_SP";  // cppcheck-suppress misra-c2012-7.4
        fmode_ex_pos_sp_id = orb_subscribe(name_buf);
    }

    (void)memset(&flight_mode_data, 0x00, sizeof(flight_mode_data));

    flightmode_mutex = lt_mutex_create();
    if (flightmode_mutex == NULL) {
        lsh_printf("[FMODE] Failed to create mode mutex\r\n");
    }

    flightmode_new_mode_switch_mutex = lt_mutex_create();
    if (flightmode_new_mode_switch_mutex == NULL) {
        lsh_printf("[FMODE] Failed to create switch mutex\r\n");
    }

    flightmode_init();
    {  // cppcheck-suppress misra-c2012-7.4
        char mode_name[] = "STOP";  // cppcheck-suppress misra-c2012-7.4
        (void)flightmode_set(mode_name);
    }

    last = hrtimer_get_us();
    lt_msleep(5);

    while (1) {
        now = hrtimer_get_us();
        delta_us = now - last;
        dt = (float)delta_us * 1e-6f;
        last = now;

        (void)orb_copy(fmode_att_id, &flight_mode_data.att, sizeof(flight_mode_data.att), 0);
        (void)orb_copy(fmode_manual_id, &flight_mode_data.manual, sizeof(flight_mode_data.manual), 0);
        (void)orb_copy(fmode_local_pos_id, &flight_mode_data.local_pos, sizeof(flight_mode_data.local_pos), 0);
        (void)orb_copy(fmode_system_id, &flight_mode_data.system, sizeof(flight_mode_data.system), 0);
        (void)orb_copy(fmode_ex_pos_sp_id, &flight_mode_data.ex_pos_sp, sizeof(flight_mode_data.ex_pos_sp), 0);

        if (lt_mutex_take(flightmode_mutex, 1000) == LT_OK) {
            result_mode_switch = flightmode_switch_mode();
            if (result_mode_switch > 0) {
                lsh_printf("[FMODE]Switch to new mode %s\r\n", flight_mode_current->name);
            }

            if (result_mode_switch < 0) {
                lsh_printf("[FMODE]Failed to switch mode %s, reason is %d\r\n",
                           flight_mode_new_mode_name, result_mode_switch);
            }

            if (flight_mode_current != NULL) {
                if (flight_mode_current->update != NULL) {
                    flight_mode_current->update(dt);
                }
                flight_mode_setpoint.timestamp = flight_mode_data.att.timestamp;
                (void)orb_publish(fmode_control_setpoint_id, &flight_mode_setpoint,
                                  sizeof(flight_mode_setpoint));
                (void)orb_publish(fmode_control_mode_id, &flight_mode_controller_mode,
                                  sizeof(flight_mode_controller_mode));
            }
            (void)lt_mutex_release(flightmode_mutex);
        }

        lt_msleep(10);
    }
}

void flightmode_start(void)  // cppcheck-suppress misra-c2012-8.7
{
    char fmode_name[] = "fmode manager";  // cppcheck-suppress misra-c2012-7.4
    (void)lt_thread_create(flightmode_thread, fmode_name, 1024, NULL, 20);
}
