#include <stdlib.h>
#include "device.h"
#include "hal_typedef.h"
#include "litos.h"

class app_imu{
    private:
        float frequency;
        
    public:
        app_imu();
        ~app_imu();
        void init(void);
        void update(float dt);
};