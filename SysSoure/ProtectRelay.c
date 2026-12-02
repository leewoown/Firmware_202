


#include "DSP28x_Project.h"
#include "parameter.h"
#include "ProtectRelay.h"
#include <stdio.h>
#include <math.h>
#include <string.h>



extern void ProtectRlyVarINIT(PrtectRelayReg *P);
extern void ProtectRlyEMSHandle(PrtectRelayReg *P);
extern void RlySeqHandle(PrtectRelayReg *P);
extern CANAReg CANARegs;   /* 충전기 CAN(0x702) 수신 카운터 CharRxCount 참조용 */

void ProtectRlyVarINIT(PrtectRelayReg *P)
{
    P->RlyMachine= PrtctRly_INIT;
    P->State.bit.NRlyDO=0;
    P->State.bit.PRlyDO=0;
    P->State.bit.PreRlyDO=0;
    P->State.all=0x0000;
    P->WakeupOn_ProRlyOnCount=0;
    P->WakeupOn_ProRlyOffCount=0;
    P->WakeupOn_PRlyOnCount=0;
    P->WakeupOn_NRlyOnCount=0;
    P->WakeupOff_PRlyOffCount=0;
    P->WakeupOff_NRlyOffCount=0;
    P->Protect_ProRlyOnCount=0;
    P->Protect_ProRlyOffCount=0;
    P->Protect_PRlyOffCount=0;
    P->Protect_NRlyOffCount=0;
    P->WakeupOn_TimeCount=0;
    P->WakeupOff_TimeCount=0;
    P->State.bit.WakeuPOnEND=0;
    P->State.bit.WakeuPOnEND=0;
}
void RlySeqHandle(PrtectRelayReg *P)
{
    switch(P->RlyMachine)
    {
        case PrtctRly_INIT : //0
             ProtectRlyVarINIT(P);
             P->State.bit.NRlyDO=0;
             P->State.bit.PreRlyDO=0;
             P->State.bit.PRlyDO=0;
             P->RlyMachine=PrtctRly_STANDBY;
        break;
        case PrtctRly_STANDBY://1
             if((P->State.bit.PRlyDI==1)||(P->State.bit.NRlyDI==1))
             {
             //   P->State.bit.RlyFaulttSate=1;
            //    P->RlyMachine=PrtctRly_RLYProtect;
             }
        //     P->State.bit.WakeuPOnEND=0;
             P->RlyMachine=PrtctRly_Ready;
        break;
        case PrtctRly_Ready ://2
             if((P->State.bit.WakeUpEN==1)&&(P->State.bit.WakeuPOnEND==0))
             {
                 P->RlyMachine=PrtctRly_RuningON;
             }
             if((P->State.bit.WakeUpEN==0)&&(P->State.bit.WakeuPOnEND==1))
             {
                P->RlyMachine=PrtctRly_RuningOFF;
             }

        break;
        case PrtctRly_RuningON://3
                P->State.bit.NRlyDO=1;
                P->State.bit.PRlyDO=0;
                delay_ms(100);
                delay_ms(100);
                delay_ms(100);
                if((P->State.bit.NRlyDO==1)&&(P->State.bit.PreRlyDO==0)&&(P->State.bit.PRlyDO==0))
                {
                    P->State.bit.PreRlyDO=1;
                    delay_ms(100);
                    delay_ms(100); // 기존 200ms

                    delay_ms(4000);   /* 기본 프리차지 4000ms (방전) */

//                    /* 충전기 연결 판별 : CharRxCount<=15 (0x702 최근 15초 내 수신, 부팅 초기값 25=미수신)
//                     * 4000ms 동안 0x702가 수신되었으면 충전기 연결 → 4000ms 추가 (총 8000ms) */
                   if(*(volatile Uint16 *)&CANARegs.CharRxCount <= 15)
                   {
                       delay_ms(4000);
                   }

                    P->State.bit.PRlyDO=1;
                    delay_ms(100);
                    delay_ms(100);
                }
                if((P->State.bit.NRlyDO==1)&&(P->State.bit.PreRlyDO==1)&&(P->State.bit.PRlyDO==1))
                {
                    ///* 충전기 연결 판별 : CharRxCount<=15 (0x702 최근 15초 내 수신, 부팅 초기값 25=미수신)
                    //  * 4000ms 동안 0x702가 수신되었으면 충전기 연결 → 4000ms 추가 (총 8000ms) */
                    //  if(*(volatile Uint16 *)&CANARegs.CharRxCount <= 15)
                    //  {
                    //      delay_ms(8000);
                    //  }

                    P->State.bit.PreRlyDO=0;
                    delay_ms(100);
                    delay_ms(100);

                }
                if((P->State.bit.NRlyDO==1)&&(P->State.bit.PreRlyDO==0)&&(P->State.bit.PRlyDO==1))
                {
                    P->State.bit.WakeuPOnEND=1;
                    P->RlyMachine=PrtctRly_Ready;
                }
        break;
        case PrtctRly_RuningOFF://2

                    P->State.bit.NRlyDO=0;
                    delay_ms(50);
                    P->State.bit.PreRlyDO=0;
                    delay_ms(50);
                    P->State.bit.PRlyDO =0;
                    delay_ms(50);
                    if((P->State.bit.NRlyDO==0)&&(P->State.bit.PreRlyDO==0)&&(P->State.bit.PRlyDO==0))
                    {
                        P->RlyMachine=PrtctRly_Ready;
                        P->State.bit.WakeuPOnEND=0;
                    }



        break;//5
     /*   case PrtctRly_ProtectpOFF:
              P->RlyMachine=PrtctRly_RuningOFF://4
        break;//6
        case PrtctRly_RLYProtect:
             P->RlyMachine=PrtctRly_RuningOFF://4
        break;
        case PrtctRly_CLEAR:
        break;
     */
        default :
        break;
    }
}

void ProtectRlyOnInit(PrtectRelayReg *P)
{
    P->WakeupOn_ProRlyOnCount=0;
    P->WakeupOn_PRlyOnCount=0;
    P->WakeupOn_ProRlyOffCount=0;
    P->State.bit.WakeuPOffEND=0;
   // P->State.bit.WakeuPOnEND=0;
    P->WakeupOff_TimeCount=0;
}
void ProtectRlyOnHandle(PrtectRelayReg *P)
{
    P->State.bit.NRlyDO=1;
    if((P->State.bit.NRlyDI==1)&&(P->State.bit.ProRlyDI==0)&&(P->State.bit.PRlyDI==0))
    {
         P->WakeupOn_ProRlyOnCount++;
         if(P->WakeupOn_ProRlyOnCount>=WakeUpOnProRlyOnTime)
         {
            // P->State.bit.PreRlyDO=1;
             P->State.bit.ProRlyDI=1;
             P->WakeupOn_ProRlyOnCount= WakeUpOnProRlyOnTime+10;
         }
    }
    if((P->State.bit.NRlyDI==1)&&(P->State.bit.ProRlyDI==1)&&(P->State.bit.PRlyDI==0))
    {
        P->WakeupOn_PRlyOnCount++;
        if(P->WakeupOn_PRlyOnCount>=WakeUpOnPRlayOnTime)
        {
            P->State.bit.PRlyDO=1;
            P->WakeupOn_PRlyOnCount=WakeUpOnPRlayOnTime+10;
        }
    }
    if((P->State.bit.NRlyDI==1)&&(P->State.bit.ProRlyDI==1)&&(P->State.bit.PRlyDI==1))
    {
        P->WakeupOn_ProRlyOffCount++;
        if(P->WakeupOn_ProRlyOffCount>=WakeUpOnProRlyOffTime)
        {
            P->State.bit.PreRlyDO=0;
            P->State.bit.ProRlyDI=0;
            P->WakeupOn_ProRlyOffCount=WakeUpOnProRlyOffTime+10;
        }
    }
    if((P->State.bit.NRlyDI==1)&&(P->State.bit.ProRlyDI==0)&&(P->State.bit.PRlyDI==1))
    {
        P->State.bit.NRlyDO=1;
        P->State.bit.PRlyDO=1;
        P->State.bit.WakeuPOnEND=1;
    }
}
void ProtectRlyEMSHandle(PrtectRelayReg *P)
{
    P->State.bit.PRlyDO=0;
    P->State.bit.ProRlyDI=1;
    if((P->State.bit.NRlyDI==1)&&(P->State.bit.ProRlyDI==0))
    {
         P->Protect_NRlyOffCount++;
         if(P->Protect_NRlyOffCount>=ProtectOFFTNRelayOFFTime)
         {
             P->State.bit.NRlyDO=0;
             P->State.bit.PreRlyDO=0;
             P->State.bit.PRlyDO=0;
             P->WakeupOff_NRlyOffCount= WakeUpOFFTNRelayOFFTime+10;
         }
    }
}


