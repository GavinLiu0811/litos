#include "vector.h"
#include <math.h>

struct vector3f_s  vector3f_from_array(float array[3])
{
    struct vector3f_s ret;
    
    for(int i = 0;i < 3;i++){
        ret.data[i] = array[i];
    }
    
    return ret;
}

struct vector3f_s  vector3f_init(float x,float y,float z)
{
    struct vector3f_s ret;
    
    ret.data[0] = x;
    ret.data[1] = y;
    ret.data[2] = z;
    
    return ret;
}

struct vector3f_s  vector3f_scale(struct vector3f_s src,float scale)
{
    struct vector3f_s dst;
    
    for(int i = 0;i < 3;i++){
        dst.data[i] = src.data[i] * scale;
    }
    
    return dst;
}

struct vector3f_s  vector3f_normlize(struct vector3f_s src)
{
    float len;
    struct vector3f_s dst;
    
    len = vector3f_length(src);
    
    for(int i = 0;i < 3;i++){
        dst.data[i] = src.data[i] / len;
    }
    
    return dst;
}

struct vector3f_s  vector3f_add(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s dst;
    
    dst.data[0] = a.data[0] + b.data[0];
    dst.data[1] = a.data[1] + b.data[1];
    dst.data[2] = a.data[2] + b.data[2];
    
    return dst;
}

struct vector3f_s  vector3f_minus(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s dst;
    
    dst.data[0] = a.data[0] - b.data[0];
    dst.data[1] = a.data[1] - b.data[1];
    dst.data[2] = a.data[2] - b.data[2];
    
    return dst;
}

struct vector3f_s  vector3f_cross(struct vector3f_s a,struct vector3f_s b)
{
    struct vector3f_s ret;
    
    ret.data[0] = a.data[1] * b.data[2] - a.data[2] * b.data[1];
    ret.data[1] = a.data[2] * b.data[0] - a.data[0] * b.data[2];
    ret.data[2] = a.data[0] * b.data[1] - a.data[1] * b.data[0];
    
    return ret;
}

float  vector3f_dot(struct vector3f_s a,struct vector3f_s b)
{
    return a.data[0] * b.data[0] + a.data[1] * b.data[1] + a.data[2] * b.data[2];
}

float  vector3f_length(struct vector3f_s a)
{
    return sqrtf(vector3f_dot(a,a));
}

struct vector3f_s  vector3f_abs(struct vector3f_s a)
{
    struct vector3f_s ret;

    ret.data[0] = fabs(a.data[0]);
    ret.data[1] = fabs(a.data[1]);
    ret.data[2] = fabs(a.data[2]);
    
    return ret;
}

struct matrix3f_s matrix3f_from_array(float array[9])
{
    int i,j;
    struct matrix3f_s ret;

    for(i = 0; i < 3; i++){
        for(j = 0; j < 3; j++){
            ret.data[i][j] = array[i*3 + j];
        }
    }
    return ret;
}

struct matrix3f_s matrix3f_multiply(struct matrix3f_s a, struct matrix3f_s b)
{
    int i,j;
    struct matrix3f_s ret;

    for(i = 0; i < 3; i++){
        for(j = 0; j < 3; j++){
            ret.data[i][j] = a.data[i][0] * b.data[0][j] + a.data[i][1] * b.data[1][j] + a.data[i][2] * b.data[2][j];
        }
    }
    return ret;
}

struct matrix3f_s  matrix3f_scale(struct matrix3f_s src, float scale)
{
    struct matrix3f_s dst;
    
    for(int i = 0;i < 3;i++){
		for(int j = 0; j < 3; j++){
        	dst.data[i][j] = src.data[i][j] * scale;
		}
    }
    
    return dst;
}

struct vector3f_s  matrix3f_rotate(struct vector3f_s src, struct matrix3f_s r)
{
    struct vector3f_s dst;

    for(int i = 0; i < 3; i++){
        dst.data[i] = r.data[i][0] * src.data[0] + r.data[i][1] * src.data[1] + r.data[i][2] * src.data[2];
    }

    return dst;
}


struct matrix3f_s  matrix3f_transpose(struct matrix3f_s src)
{
	struct matrix3f_s dst;

	for(int i = 0; i < 9; i++){
		int c = i / 3;
		int r = i % 3;

		dst.data[c][r] = src.data[r][c];
	}
	
	return dst;
}

#include "stdio.h"

void print_matrix2(char *name, struct matrix3f_s mat)
{
	printf("%s = \r\n", name);
	for(int i = 0; i < 9; i++){
		printf(" %12.6f ",mat.data[i/3][i%3]);
		if(i%3 == 2){
			printf("\r\n");
		}
	}
}

float matrix3f_det2( struct matrix3f_s src, int i, int j)
{
	float A[2][2];

	int m = 0,n = 0;

	for(int k = 0; k < 3; k++){
		if( k == i ){
			continue;
		}

		for(int s = 0; s < 3; s++){
			if(s == j){
				continue;
			}	

			A[m][n] = src.data[k][s];
			n++;
		}
		n = 0;
		m++;
	}

	return A[0][0] * A[1][1] - A[0][1] * A[1][0];
}

float matrix3f_det3( struct matrix3f_s src)
{
	return src.data[0][0] * matrix3f_det2(src, 0, 0) - src.data[0][1] * matrix3f_det2(src, 0, 1) + src.data[0][2] * matrix3f_det2(src, 0, 2);
}

struct matrix3f_s matrix3f_adjugate(struct matrix3f_s src)
{
	struct matrix3f_s dst;
	
	for(int i = 0; i < 3; i++){
		for(int j = 0; j < 3; j++){
			if((i+1+j+1) % 2 == 0){
				dst.data[i][j] = matrix3f_det2(src, i, j);
			}else{
				dst.data[i][j] = -1.f * matrix3f_det2(src, i, j);
			}
		}
	}


	return matrix3f_transpose(dst);
}

struct matrix3f_s matrix3f_inverse( struct matrix3f_s src)
{
	struct matrix3f_s dst = {0};

	struct matrix3f_s src_adj = matrix3f_adjugate(src);

	print_matrix2("src adj",src_adj);

	float  det_src = matrix3f_det3(src);

	printf("det_src = %f    \r\n",det_src);

	if(fabs(det_src - 0.f) < 1e-8f){
		return dst;
	}

	dst = matrix3f_scale(src_adj, 1.f / det_src);

	return dst;
}



/* may have bug */
struct matrix3f_s matrix3f_inverse_lu( struct matrix3f_s src)
{
	int ord = 3;
	struct matrix3f_s dst = {0};

    float l[ord][ord], u[ord][ord];
    float l_inverse[ord][ord], u_inverse[ord][ord];

    int i, j, k;
    float s, t;

	for(i = 0; i < 3; i++){
		for(j = 0; j < 3; j++){
			l[i][j] = 0.f;
			u[i][j] = 0.f;
			l_inverse[i][j] = 0.f;
			u_inverse[i][j] = 0.f;
		}
	}
     
    for (i = 0; i < ord;i++){       //计算l矩阵对角线
        l[i][i] = 1;
    }
 
    for (i = 0;i < ord;i++){
        for (j = i;j < ord;j++){
            s = 0;
            for (k = 0;k < i;k++)
            {
                s += l[i][k] * u[k][j];
            }
            u[i][j] = src.data[i][j] - s;      //按行计算u值           
        }
 
        for (j = i + 1;j < ord;j++){
            s = 0;
            for (k = 0; k < i; k++){
                s += l[j][k] * u[k][i];
            }
            l[j][i] = (src.data[j][i] - s) / u[i][i];      //按列计算l值
        }
    }
 
    for (i = 0;i < ord;i++){        //按行序，行内从高到低，计算l的逆矩阵
        l_inverse[i][i] = 1;
    }

    for (i= 1;i < ord;i++){
        for (j = 0;j < i;j++){
            s = 0;
            for (k = 0;k < i;k++){
                s += l[i][k] * l_inverse[k][j];
            }
            l_inverse[i][j] = -s;
        }
    }
 
    for (i = 0;i < ord;i++){                   //按列序，列内按照从下到上，计算u的逆矩阵
        u_inverse[i][i] = 1 / u[i][i];
    }

    for (i = 1;i < ord;i++){
        for (j = i - 1;j >=0;j--){
            s = 0;
            for (k = j + 1;k <= i;k++){
                s += u[j][k] * u_inverse[k][i];
            }
            u_inverse[j][i] = -s / u[j][j];
        }
    }
 
    for (i = 0;i < ord;i++){            //计算矩阵a的逆矩阵
        for (j = 0;j < ord;j++){
            for (k = 0;k < ord;k++){
                dst.data[i][j] += u_inverse[i][k] * l_inverse[k][j];
            }
        }
    }

	return dst;
}
