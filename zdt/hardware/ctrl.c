#include "ctrl.h"
#include "zdt.h"
#include "math.h"
float rate; //倍率

#ifndef MAX
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#endif
uint16_t x1=0,y1=0,x2=0,y2=0;
void y(uint16_t len)
{		
		
    uint16_t y = len * rate;
    Emm_V5_Pos_Control6(10,1,1000,200, y,1,0);
   
}
void x(uint16_t len)
{
	
    uint16_t x = len * rate;
    Emm_V5_Pos_Control1(1,1,10,5, x,1,0);
    
}
void go(uint16_t xx, uint16_t yy)
{		
	y1=yy;
	x1=xx;
   y(y1);
	uint32_t yi;
	yi = ABS(y1-y2)*rate*20;
 
	

   x(x1);
	uint32_t xi;
	xi = ABS(x1-x2)*rate*20;
	uint32_t t = MAX(yi, xi);
	if(t<=20) t =20;
	HAL_Delay(t);

	y2=y1;
	x2=x1;
}

