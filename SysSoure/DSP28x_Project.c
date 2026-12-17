
#include "parameter.h"
#include "SysVariable.h"
#include "DSP28x_Project.h"
#include "BATAlgorithm.h"
#include "stdio.h"
#include "math.h"
#include <string.h>

extern void SysTimerINIT(SystemReg *s);
extern void CANRegVarINIT(CANAReg *P);
extern void SysVarINIT(SystemReg *s);
extern void SysDigitalInput(SystemReg *sys);
extern void SysDigitalOutput(SystemReg *sys);
extern void CANATX(unsigned int ID, unsigned char Length, unsigned int Data0, unsigned int Data1,unsigned int Data2,unsigned int Data3);
extern void SysCalVoltageHandle(SystemReg *s);
extern void SysCalCurrentHandle(SystemReg *s);
extern void SysCalTemperatureHandle(SystemReg *s);
extern void MDCalVoltandTemsHandle(SystemReg *P);
extern void SysFaultCheck(SystemReg *s);
extern void SysAlarmtCheck(SystemReg *s);
extern void SysCalSocZoneHandle(SystemReg *s);
extern int float32ToInt(float32 Vaule, Uint32 Num);
extern void TempTemps(SystemReg *s);
extern void PWRRlyHoldHandle(SystemReg *p);
extern Uint16 SocHoldReqU16;
extern void PWRHoldHandle(SystemReg *P);
//extern SystemReg       SysRegs;

#define A 1664525
#define C 1013904223
#define M 4294967296 // 2^32

//TODO : [튜닝] 시험 결과 따라 CHARGE_END_SOC / CHARGE_END_CURRENT 값 조정
/* Charge stop thresholds : tune these by test result */
#define CHARGE_END_SOC      100.0F   /* stop when SOC reaches this (%) */
#define CHARGE_END_CURRENT  9.6F     /* and current falls to this (A) = 0.04C of 240Ah */


void TempTemps(SystemReg *s)
{

//    s->NumA=(float32)(s->MainIsr1/3000);
}

void CANATX(unsigned int ID, unsigned char Length, unsigned int Data0, unsigned int Data1,unsigned int Data2,unsigned int Data3)
{
    struct ECAN_REGS ECanaShadow;
    unsigned int CANWatchDog=0;
    unsigned int Data0Low, Data0High, Data1Low, Data1High;
    unsigned int Data2Low, Data2High, Data3Low, Data3High;

 //   CANWatchDog=0;

    Data0Low  = 0x00ff&Data0;
    Data0High = 0x00ff&(Data0>>8);
    Data1Low  = 0x00ff&Data1;
    Data1High = 0x00ff&(Data1>>8);
    Data2Low  = 0x00ff&Data2;
    Data2High = 0x00ff&(Data2>>8);
    Data3Low  = 0x00ff&Data3;
    Data3High = 0x00ff&(Data3>>8);

    EALLOW;
    ECanaShadow.CANME.all = ECanaRegs.CANME.all;
    ECanaShadow.CANME.bit.ME31=0;
    ECanaRegs.CANME.bit.ME31= ECanaShadow.CANME.bit.ME31;

    ECanaMboxes.MBOX31.MSGID.all = 0UL;
    ECanaMboxes.MBOX31.MSGID.bit.IDE = 0U;                 // 표준 프레임
    ECanaMboxes.MBOX31.MSGID.bit.STDMSGID = (Uint16)(ID & 0x07FFU); // 11-bit

    ECanaMboxes.MBOX31.MSGCTRL.bit.RTR = 0U;
    ECanaMboxes.MBOX31.MSGCTRL.bit.DLC=Length;

    ECanaMboxes.MBOX31.MDL.byte.BYTE0=Data0Low;
    ECanaMboxes.MBOX31.MDL.byte.BYTE1=Data0High;
    ECanaMboxes.MBOX31.MDL.byte.BYTE2=Data1Low;
    ECanaMboxes.MBOX31.MDL.byte.BYTE3=Data1High;
    ECanaMboxes.MBOX31.MDH.byte.BYTE4=Data2Low;
    ECanaMboxes.MBOX31.MDH.byte.BYTE5=Data2High;
    ECanaMboxes.MBOX31.MDH.byte.BYTE6=Data3Low;
    ECanaMboxes.MBOX31.MDH.byte.BYTE7=Data3High;

    ECanaShadow.CANME.all = ECanaRegs.CANME.all;
    ECanaShadow.CANME.bit.ME31 = 1U;
    ECanaRegs.CANME.all = ECanaShadow.CANME.all;
    EDIS;
    ECanaRegs.CANTRS.bit.TRS31 = 1U;

    while (ECanaRegs.CANTA.bit.TA31 == 0U)
    {
        if (++CANWatchDog > 2000U)
        {
           break; // 타임아웃
       }
    }
    // TA31 플래그 클리어
    if (ECanaRegs.CANTA.bit.TA31 == 1U)
    {
       ECanaRegs.CANTA.bit.TA31 = 1U;
    }
}
void SysTimerINIT(SystemReg *s)
{
    s->SysMachine=INIT;
    s->Maincount=0;
    s->MainIsr1=0;
    s->CANRXCOUNT=0;
    s->CANRXMailBox00Count=0;
    s->CANRXMailBox01Count=0;
    s->CANRXMailBox02Count=0;
    s->CANRXMailBox03Count=0;
    s->CANRXMailBox04Count=0;
    s->SysRegTimer5msecCount=0;
    s->SysRegTimer10msecCount=0;
    s->SysRegTimer50msecCount=0;
    s->SysRegTimer100msecCount=0;
    s->SysRegTimer300msecCount=0;
    s->SysRegTimer500msecCount=0;
    s->BalanceModeCount=0;
    s->BalanceTimeCount=0;

}
void SysVarINIT(SystemReg *s)
{
    s->CanComEable=0;
    s->PMSysCMDResg.all=0;
    s->SysStateReg.Word.DataH=0X0000;
    s->SysStateReg.Word.DataL=0X0000;
    s->SysStateReg.bit.BSACHAEnable = 1u;        /* keep charge enable from boot so charger is not refused */

    s->SysAlarmReg.Word.DataH=0;
    s->SysAlarmReg.Word.DataL=0;
    s->SysFaultReg.Word.DataH=0;
    s->SysFaultReg.Word.DataL=0;
    s->SysProtectReg.Word.DataH=0;
    s->SysProtectReg.Word.DataL=0;

    s->SysDigitalInputReg.all=0x0000;
    s->SysDigitalOutPutReg.all=0x0000;
    s->SysCurrentData.all=0x80000000;
    s->SlaveISOSPIErrReg.all=0;
    s->IDSWReg.all=0;
    s->InitValuleCnt=0;


    s->Test=0;
    s->Maincount=0;
    s->MainIsr1=0;
    s->CANRXCOUNT=0;
    s->CANRXMailBox00Count=0;
    s->CANRXMailBox01Count=0;
    s->CANRXMailBox02Count=0;
    s->CANRXMailBox03Count=0;
    s->CANRXMailBox04Count=0;
    s->SysRegTimer5msecCount=0;
    s->SysRegTimer10msecCount=0;
    s->SysRegTimer50msecCount=0;
    s->SysRegTimer100msecCount=0;
    s->SysRegTimer300msecCount=0;
    s->SysRegTimer500msecCount=0;
    s->SysRegTimer1000msecCount=0;

    s->CellVoltsampling=0;
    s->CellTempssampling=0;
    s->VoltTempsReadCount=0;
//    s->SysCanRxCount=0;
    s->AlarmStatecount=0;
    s->ProtectStatecount=0;
    s->BalanceModeCount=0;
    s->BalanceTimeCount=0;

    s->RelayCheck=0;
    s->SysVoltageMaxNum=0;
    s->SysVoltageMinNum=0;
    s->SysTemperatureMaxNum=0;
    s->SysTemperatureMinNum=0;
    s->SysPackVoltageF=0;
    s->SysPackCurrentF=0;
    s->SysPackCurrentAsbF=0;
    s->SysCellMaxVoltageF=0;
    s->SysCellMinVoltageF=0;
    s->SysCellDivVoltageF=0;
    s->SysCellAgvVoltageF=0;
    s->BalanceRefVoltageF=0;
    s->SysPackParallelVoltageF=0;
    s->SysCellMaxTemperatureF=0;
    s->SysCellMaxTemperatureF=0;
    s->SysCellMinTemperatureF=0;
    s->SysCellDivTemperatureF=0;
    s->SysCellAgvTemperatureF=0;

    s->SysCHARGPWRContintyF=0;
    s->SysCHARGPWRContintyTGTF=0;
    s->SysCHARGPWRContintyDivF=0;

    s->SysDISCHAPWRContintyF=0;
    s->SysDISCHAPWRContintyTGTF=0;
    s->SysDISCHAPWRContintyDivF=0;

    s->SysCHARGPWRPeakF=0;
    s->SysDISCHAPWRPeakF=0;
    s->SysPackIsoRegsF=10.0;
    s->SysSOCF=0;
    s->SysSOHF=0;
    s->SysAhF=0;
    s->SysISOResisF=0;

   /*
    s->BAPackOCCount=0;
    s->BAPackOVCount=0;
    s->BAPackUVCount=0;
    s->BACellOVCount=0;
    s->BACellUVCount=0;
    s->BACellUBVCount=0;
    s->BACellUBTCount=0;*/

    s->VCUCANErrCheck=0;
    s->CTCANErrCheck=0;
    s->HMICANErrCheck=0;
    s->SlaveReadVoltEn.all =0;
    s->SlaveReadVoltEn.bit.SlaveBMS00=1;
    s->SlaveReadVoltEn.bit.SlaveBMS01=1;
    s->SlaveReadVoltEn.bit.SlaveBMS02=1;
    s->SlaveReadVoltEn.bit.SlaveBMS03=1;
    s->SlaveReadVoltEn.bit.SlaveBMS04=1;
    s->SlaveReadVoltEn.bit.SlaveBMS05=1;

    s->SlaveReadVoltEn.bit.SlaveBMS06=1;
    s->SlaveReadVoltEn.bit.SlaveBMS07=1;
    s->SlaveReadVoltEn.bit.SlaveBMS08=1;
    s->SlaveReadVoltEn.bit.SlaveBMS09=1;
    s->SlaveReadVoltEn.bit.SlaveBMS10=1;
    s->SlaveReadVoltEn.bit.SlaveBMS11=1;

    s->SlaveReadTempsEn.all = 0;
    s->SlaveReadTempsEn.bit.SlaveBMS00=1;
    s->SlaveReadTempsEn.bit.SlaveBMS01=1;
    s->SlaveReadTempsEn.bit.SlaveBMS02=1;
    s->SlaveReadTempsEn.bit.SlaveBMS03=1;
    s->SlaveReadTempsEn.bit.SlaveBMS04=1;
    s->SlaveReadTempsEn.bit.SlaveBMS05=1;

    s->SlaveReadTempsEn.bit.SlaveBMS06=1;
    s->SlaveReadTempsEn.bit.SlaveBMS07=1;
    s->SlaveReadTempsEn.bit.SlaveBMS08=1;
    s->SlaveReadTempsEn.bit.SlaveBMS09=1;
    s->SlaveReadTempsEn.bit.SlaveBMS10=1;
    s->SlaveReadTempsEn.bit.SlaveBMS11=1;

    memset(&s->SlaveVoltErrCount[0],0,sizeof(Uint16)*32);
    memset(&s->SysAlarmCont[0],0,sizeof(Uint16)*16);
    memset(&s->SlaveTempsErrCount[0],0,sizeof(Uint16)*32);
    memset(&s->SlaveBalanErrCount[0],0,sizeof(Uint16)*32);
   // memset(&s->ProtectDelayCount[0],0,sizeof(Uint16)*32);
    memset(&s->SysCellVoltageF[0],0.0,sizeof(float32)*C_SysCellVoltEa);
    memset(&s->SysCelltemperatureF[0],0.0,sizeof(float32)*C_SysCellTempEa);
    memset(&s->MDVoltageF[0],0.0,sizeof(float32)*6);
    memset(&s->MDCellVoltAgvF[0],0.0,sizeof(float32)*6);
    memset(&s->MDCellTempsAgvF[0],0.0,sizeof(float32)*6);
}
void CANRegVarINIT(CANAReg *P)
{
/*    P->SWTypeVer=0;

    P->CellNumStart=0;;
    P-> NumberShift=0;;
    P->CellVotlageNumber=0;;
    P->CellVotlageMaxNumber=0;;
    P->CellVoltageNum=0;
    P->PMSCMDRegs.all=0;
    P->BAT80VDigitalOutPutReg.all=0;
    P->SwVerProducttype.all=0;
    P->BatConfParallelSerial.all=0;
    memset(&P->Salve1VoltageCell[0],0,12);
    P->CellNumTStart=0;
    P->NumberTShift=0;
    P->CellTemperatureNumber=0;
    P->CellTemperatureMaxNumber=0;
    P->CellTemperatureNum=0;
    memset(&P->Salve1temperatureCell[0],0,12);*/
    /*
     *
     */
    P->SysConFig=0;
    P->SysStatus.all=0;
    P->SysPackSOC=0;
    P->SysPackSOH=0;
    P->SysPackAh=0;
    P->SysPackAh=0;
    P->SysPackPT=0;
    P->SysPackVotageBuf=0;
    P->SysPackVotageBuf=0;
    P->SysCHARGPWRContinty=0;
    P->SysDISCHAPWRContinty=0;
    P->SysCHARGPWRPeak=0;
    P->SysDISCHAPWRPeak=0;
  //  P->SysCellVoltage[SysCellVoltCount];
  //  P->SysCelltemperature[SysCellVoltCount];
    P->CellVoltageMax=0;
    P->CellVoltageMin=0;
    P->CellVoltageAgv=0;
    P->CellVoltageDiv=0;
    P->CellVoltageMaxNum=0;
    P->CellVoltageMinNum=0;

    P->CellTemperaturelMAX=0;
    P->CellTemperaturelMIN=0;
    P->CellTemperatureAVG=0;
    P->CellTemperatureDiv=0;
    P->CellTemperatureMaxNum=0;
    P->CellTemperatureMinNUM=0;
    P->HMICMDRegs.all=0;
    P->HMICEllVoltMin=0;
    P->HMICEllTempsAgv=0;

    P->HMICellVoltCout=0;
    P->HMICellTempsCout=0;
    P->HMICellVoltNum=0;
    P->HMICellTempsNum=0;
    P->HMIISOSPIErrNum=0;
    P->HMISocInitValue=0;
    P->MailBoxRxCount=0;
    P->MailBox0RxCount=0;
    P->MailBox1RxCount=0;
    P->MailBox2RxCount=0;
    P->MailBox3RxCount=0;
    memset(&P->MDVoltage[0],0.0,6);
    memset(&P->MDCellVoltAgv[0],0.0,6);
    memset(&P->MDCellTempsAgv[0],0.0,6);
    memset(&P->SysCellVoltage[0],0.0,C_SysCellTempEa);
    memset(&P->SysCelltemperature[0],0.0,C_SysCellTempEa);
    P->PMSCMDRegs.all =0;
    P->HMICMDRegs.all =0;
    P->ChargerStateRegs.all=0;
    P->SysStatus.all=0;
    P->VcuRxFlg=0;
    P->CharRxFlg=0;
    P->VCURxCout=0;
    P->CharRxCount=25;   /* 부팅 시 충전기 0x702 미수신 상태(>15)로 시작 : 0이면 충전기 연결로 오판 */
    P->CANCom_0x61DDate0=0;
    P->CANCom_0x61DDate1=0;
    P->CANCom_0x61DDate2=0;
    P->CANCom_0x61DDate3=0;
    P->SlaveBMSNumCout=0;
    P->CellNumCount=0;
}
void MDCalInit(SystemReg *P)
{
    memset(&P->MDVoltageF[0],0.0,sizeof(float32)*6);
    memset(&(P->MDCellVoltAgvF[0]),0.0,sizeof(float32)*6);
    memset(&P->MDCellTempsAgvF[0],0.0,sizeof(float32)*6);
    P->MDNumber=2;
}

void MDCalVoltandTemsHandle(SystemReg *P)
{

  int i=0;
  float32 ModVolt=0.0;
  float32 ModTemps=0.0;
  unsigned int MDCellPosStart=0;
  unsigned int MDCellPosCount=0;
  //unsigned int MDCellPosStop=0;
  if(P->MDNumber>C_SysModuleEa)
  {
      P->MDNumber=0;
  }
  MDCellPosStart = P->MDNumber  * C_ModuleMEAEa;
  MDCellPosCount = MDCellPosStart+C_ModuleMEAEa;
  switch(P->MDNumber)
  {
      case 0:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 1:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 2:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 3:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 4:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 5:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 6:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 7:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 8:
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModVolt=ModVolt+P->SysCellVoltageF[i];
              }
              for(i=MDCellPosStart; i<MDCellPosCount ;i++)
              {
                  ModTemps=ModTemps+P->SysCelltemperatureF[i];
              }
              P->MDVoltageF[P->MDNumber]=ModVolt;
              P->MDCellVoltAgvF[P->MDNumber]=P->MDVoltageF[P->MDNumber]/C_ModuleMEAEa;
              P->MDCellTempsAgvF[P->MDNumber]=ModTemps/C_ModuleMEAEa;
      break;
      case 9:

      break;
      default:
      break;
  }

}
void SysCalSocZoneHandle(SystemReg *s)
{
    float32 CellVagF;

    /* zone 경계는 BATAlgorithm.h 매크로를 단일 출처로 사용 */
    /*   V_DispSoc0F=3.160 / V_FlatStartF=3.295 / V_FlatEndF=3.340 / V_DispSoc100F=3.360 */
    const float32 V_ZoneHystF   = 0.010f;   /* zone boundary hysteresis 10mV */
    if(s == (SystemReg *)0)
    {
        return;
    }

    CellVagF = s->SysCellAgvVoltageF;

    /* Limit cell voltage inside table range */
    if(CellVagF < V_DispSoc0F)
    {
        CellVagF = V_DispSoc0F;
    }
    else if(CellVagF > V_DispSoc100F)
    {
        CellVagF = V_DispSoc100F;
    }
    /* Choose SOC init rule by zone */
    if(s->SysStateReg.bit.INITOK == 0u)
    {
        /* boot : decide zone by simple compare (no hysteresis) */
        if((CellVagF < V_FlatStartF) || (CellVagF > V_FlatEndF))
        {
            s->SysSocInitRule = SOC_ZONE_cellVolt;
        }
        else
        {
            s->SysSocInitRule = SOC_ZONE_NVR;
        }
    }
    else
    {
        /* run : hysteresis to stop edge bounce */
        if(s->SysSocInitRule == SOC_ZONE_NVR)
        {
            /* now in Flat : leave to Sharp only after passing the margin */
            if((CellVagF < (V_FlatStartF - V_ZoneHystF)) ||   /* < 3.285V */
               (CellVagF > (V_FlatEndF   + V_ZoneHystF)))     /* > 3.350V */
            {
                s->SysSocInitRule = SOC_ZONE_cellVolt;
            }
            /* 3.285 ~ 3.350V : keep NVR */
        }
        else
        {
            /* now in Sharp : enter Flat only when inside flat range */
            if((CellVagF >= V_FlatStartF) &&   /* >= 3.295V */
               (CellVagF <= V_FlatEndF))       /* <= 3.340V */
            {
                s->SysSocInitRule = SOC_ZONE_NVR;
            }
            /* otherwise keep cellVolt */
        }
    }
}


void SysCalVoltageHandle(SystemReg *s)
{

    Uint16  CellCount=0;
    Uint16  CellSize=0;
    Uint16  ModuleCount=0;
    Uint16  ModuleSize=0;
    float32 SysModuleMaxVoltageF=0.0;
    float32 SysModuleMinVoltageF=0.0;
    float32 SysCellMaxVoltageF=0;
    float32 SysCellMinVoltageF=0;
    float32 SysVoltageBufF=0;
    SysCellMaxVoltageF =s->SysCellVoltageF[0];
    SysCellMinVoltageF =s->SysCellVoltageF[0];
    CellSize = C_SysCellVoltEa;//24
    ModuleSize=C_SysModuleEa;
    for(CellCount=0;CellCount<CellSize;CellCount++)
    {
         if (SysCellMaxVoltageF <= s->SysCellVoltageF[CellCount])
         {
             SysCellMaxVoltageF    =  s->SysCellVoltageF[CellCount];
             s->SysVoltageMaxNum=CellCount;
         }
         if (SysCellMinVoltageF >= s->SysCellVoltageF[CellCount])
         {
             SysCellMinVoltageF    =  s->SysCellVoltageF[CellCount];
             s->SysVoltageMinNum=CellCount;
         }
    }
  //  for(CellCount=0;CellCount<CellSize;CellCount++)
    s->SysCellMaxVoltageF    = SysCellMaxVoltageF;
    s->SysCellMinVoltageF    = SysCellMinVoltageF;
    s->SysCellDivVoltageF    = s->SysCellMaxVoltageF-s->SysCellMinVoltageF;


    CellSize = C_SysCellVoltEa;
    for(CellCount=0;CellCount<CellSize;CellCount++)
    {
        SysVoltageBufF = SysVoltageBufF+ s->SysCellVoltageF[CellCount];
    }
    s->SysPackVoltageF      = SysVoltageBufF;
    s->SysCellAgvVoltageF   =  (float32)s->SysPackVoltageF/CellSize;

    //
    SysModuleMinVoltageF =s->MDVoltageF[0];
    SysModuleMaxVoltageF =s->MDVoltageF[0];
    ModuleSize=2;
    for(ModuleCount=0;ModuleCount<ModuleSize;ModuleCount++)
    {
        if (SysModuleMaxVoltageF <= s->MDVoltageF[ModuleCount])
        {
            SysModuleMaxVoltageF =  s->MDVoltageF[ModuleCount];
        }
        if (SysModuleMinVoltageF >= s->MDVoltageF[ModuleCount])
        {
            SysModuleMinVoltageF    =  s->MDVoltageF[CellCount];
        }
    }
    s->SysPackParallelVoltageF= SysModuleMaxVoltageF;
}
void SysCalTemperatureHandle(SystemReg *s)
{

    Uint16  CellCount=0;
    Uint16  CellSize=30;
    float32 tmax, tmin;
    float32 SysTemperatureBufF=0;
    tmax = tmin =s->SysCelltemperatureF[0];

    for(CellCount=1;CellCount<CellSize;CellCount++)
    {
         float32 t = s->SysCelltemperatureF[CellCount];
         if (t >tmax)
         {
             tmax    = t;
             s->SysTemperatureMaxNum=CellCount;
         }
         if (t < tmin)
         {
             tmin    = t;
             s->SysTemperatureMinNum=CellCount;
         }
    }

    s->SysCellMaxTemperatureF    = tmax;
    s->SysCellMinTemperatureF    = tmin;
    s->SysCellDivTemperatureF    = tmax-tmin;

    for(CellCount=0;CellCount<CellSize;CellCount++)
    {
        SysTemperatureBufF = SysTemperatureBufF+ s->SysCelltemperatureF[CellCount];
    }
    s->SysCellAgvTemperatureF   = (float32)SysTemperatureBufF/CellSize;
}

void SysCalCurrentHandle(SystemReg *s)
{
    long  CurrentCT  = 0;
    float32 Currentbuf = 0;
    CurrentCT  = s->SysCurrentData.all;
    CurrentCT  =  CurrentCT - 0x80000000;

    Currentbuf        =  ((float)CurrentCT)/1000;          // (mA to A) CAB500 resolution 1mA
    s->SysPackCurrentF  = -1.0 * Currentbuf;    // Decide Current sensor's direction

    if(s->SysPackCurrentF>=500.0)
    {
        s->SysPackCurrentF=500.0;
    }
    if(s->SysPackCurrentF<=-500.0)
    {
        s->SysPackCurrentF=-500.0;
    }
    if(s->SysPackCurrentF < 0)
    {
        s->SysPackCurrentAsbF =-1.0 * s->SysPackCurrentF;
    }
    else
    {
        s->SysPackCurrentAsbF =s->SysPackCurrentF;
    }

}
/******************************************************************************
 * Function : SysAlarmtCheck
 * Description :
 *  Battery System Warning(Alarm) 상태 검사
 *
 *  - Alarm 조건은 100ms 유지 시 발생
 *  - Alarm 발생 시 Warning Flag Set
 *  - BPA_Protect_Status = 0x01 수준의 Warning 상태 전송 개념
 *  - Rly Stat = P, N ON 상태에서 Warning flag 전송
 *
 *  호출주기 : 1ms
 ******************************************************************************/
void SysAlarmtCheck(SystemReg *s)
{
    const Uint16 AlarmDelayCnt = 100u;

    /*----------------------------------------------------------------------
     0. Pack Over Current Alarm
     ----------------------------------------------------------------------
     Discharge : ON = 300.0A, OFF = 270.0A
     Charge    : ON =  30.0A, OFF =  28.5A
    ----------------------------------------------------------------------*/
    if(s->SysStateReg.bit.SysDisCharMode == 1u)
    {
        if(Hyst_On(s->SysPackCurrentAsbF, 300.0f))
        {
            if(s->SysAlarmCont[0] < AlarmDelayCnt) { ++s->SysAlarmCont[0]; }
            if(s->SysAlarmCont[0] >= AlarmDelayCnt)
            {
                s->SysAlarmReg.bit.PackVCur_OC = 1u;
            }
        }
        else
        {
            if(s->SysAlarmReg.bit.PackVCur_OC == 0u)
            {
                s->SysAlarmCont[0] = 0u;
            }
            if(Hyst_Off(s->SysPackCurrentAsbF, 270.0f))
            {
                s->SysAlarmCont[0] = 0u;
                s->SysAlarmReg.bit.PackVCur_OC = 0u;
            }
        }
    }
    else
    {
        if(Hyst_On(s->SysPackCurrentAsbF, 31.0f))
        {
            if(s->SysAlarmCont[0] < AlarmDelayCnt) { ++s->SysAlarmCont[0]; }
            if(s->SysAlarmCont[0] >= AlarmDelayCnt)
            {
                s->SysAlarmReg.bit.PackVCur_OC = 1u;
            }
        }
        else
        {
            if(s->SysAlarmReg.bit.PackVCur_OC == 0u)
            {
                s->SysAlarmCont[0] = 0u;
            }
            if(Hyst_Off(s->SysPackCurrentAsbF, 28.5f))
            {
                s->SysAlarmCont[0] = 0u;
                s->SysAlarmReg.bit.PackVCur_OC = 0u;
            }
        }
    }

    /*----------------------------------------------------------------------
     1. Pack SOC High Alarm
     ----------------------------------------------------------------------
     ON = 100.0%, OFF = 97.0%
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysSOCF, 100.0f))
    {
        if(s->SysAlarmCont[1] < AlarmDelayCnt) { ++s->SysAlarmCont[1]; }
        if(s->SysAlarmCont[1] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.PackVSOC_OV = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.PackVSOC_OV == 0u)
        {
            s->SysAlarmCont[1] = 0u;
        }
        if(Hyst_Off(s->SysSOCF, 97.0f))
        {
            s->SysAlarmCont[1] = 0u;
            s->SysAlarmReg.bit.PackVSOC_OV = 0u;
        }
    }

    /*----------------------------------------------------------------------
     2. Pack SOC Low Alarm
     ----------------------------------------------------------------------
     ON = 30.0%, OFF = 30.9%
    ----------------------------------------------------------------------*/
    if(Hyst_Off(s->SysSOCF, 30.0f))
    {
        if(s->SysAlarmCont[2] < AlarmDelayCnt) { ++s->SysAlarmCont[2]; }
        if(s->SysAlarmCont[2] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.PackVSOC_UN = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.PackVSOC_UN == 0u)
        {
            s->SysAlarmCont[2] = 0u;
        }
        if(Hyst_On(s->SysSOCF, 30.9f))
        {
            s->SysAlarmCont[2] = 0u;
            s->SysAlarmReg.bit.PackVSOC_UN = 0u;
        }
    }

    /*----------------------------------------------------------------------
     3. Pack Over Voltage Alarm
     ----------------------------------------------------------------------
     ON = 54.0V, OFF = 52.4V
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysPackParallelVoltageF, 54.0f))
    {
        if(s->SysAlarmCont[3] < AlarmDelayCnt) { ++s->SysAlarmCont[3]; }
        if(s->SysAlarmCont[3] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.PackVolt_OV = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.PackVolt_OV == 0u)
        {
            s->SysAlarmCont[3] = 0u;
        }
        if(Hyst_Off(s->SysPackParallelVoltageF, 52.4f))
        {
            s->SysAlarmCont[3] = 0u;
            s->SysAlarmReg.bit.PackVolt_OV = 0u;
        }
    }

    /*----------------------------------------------------------------------
     4. Pack Under Voltage Alarm
     ----------------------------------------------------------------------
     ON = 45.0V, OFF = 47.3V
    ----------------------------------------------------------------------*/
    if(Hyst_Off(s->SysPackParallelVoltageF, 45.0f))
    {
        if(s->SysAlarmCont[4] < AlarmDelayCnt) { ++s->SysAlarmCont[4]; }
        if(s->SysAlarmCont[4] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.PackVolt_UN = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.PackVolt_UN == 0u)
        {
            s->SysAlarmCont[4] = 0u;
        }
        if(Hyst_On(s->SysPackParallelVoltageF, 47.3f))
        {
            s->SysAlarmCont[4] = 0u;
            s->SysAlarmReg.bit.PackVolt_UN = 0u;
        }
    }

    /*----------------------------------------------------------------------
     5. Cell Over Temperature Alarm
     ----------------------------------------------------------------------
     ON = 50.0degC, OFF = 47.5degC
     기준 : 최대 셀 온도
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellMaxTemperatureF, 50.0f))
    {
        if(s->SysAlarmCont[5] < AlarmDelayCnt) { ++s->SysAlarmCont[5]; }
        if(s->SysAlarmCont[5] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.CellTemp_OT = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.CellTemp_OT == 0u)
        {
            s->SysAlarmCont[5] = 0u;
        }
        if(Hyst_Off(s->SysCellMaxTemperatureF, 47.5f))
        {
            s->SysAlarmCont[5] = 0u;
            s->SysAlarmReg.bit.CellTemp_OT = 0u;
        }
    }

    /*----------------------------------------------------------------------
     6. Cell Under Temperature Alarm
     ----------------------------------------------------------------------
     Discharge : ON = -10.0degC, OFF = 0.0degC
     Charge    : ON =   0.0degC, OFF = 0.0degC
     기준 : 최소 셀 온도
    ----------------------------------------------------------------------*/
    if(s->SysStateReg.bit.SysDisCharMode == 1u)
    {
        if(Hyst_Off(s->SysCellMinTemperatureF, -10.0f))
        {
            if(s->SysAlarmCont[6] < AlarmDelayCnt) { ++s->SysAlarmCont[6]; }
            if(s->SysAlarmCont[6] >= AlarmDelayCnt)
            {
                s->SysAlarmReg.bit.CellTemp_UT = 1u;
            }
        }
        else
        {
            if(s->SysAlarmReg.bit.CellTemp_UT == 0u)
            {
                s->SysAlarmCont[6] = 0u;
            }
            if(Hyst_On(s->SysCellMinTemperatureF, 0.0f))
            {
                s->SysAlarmCont[6] = 0u;
                s->SysAlarmReg.bit.CellTemp_UT = 0u;
            }
        }
    }
    else
    {
        if(Hyst_Off(s->SysCellMinTemperatureF, 0.0f))
        {
            if(s->SysAlarmCont[6] < AlarmDelayCnt) { ++s->SysAlarmCont[6]; }
            if(s->SysAlarmCont[6] >= AlarmDelayCnt)
            {
                s->SysAlarmReg.bit.CellTemp_UT = 1u;
            }
        }
        else
        {
            if(s->SysAlarmReg.bit.CellTemp_UT == 0u)
            {
                s->SysAlarmCont[6] = 0u;
            }
            if(Hyst_On(s->SysCellMinTemperatureF, 0.0f))
            {
                s->SysAlarmCont[6] = 0u;
                s->SysAlarmReg.bit.CellTemp_UT = 0u;
            }
        }
    }

    /*----------------------------------------------------------------------
     8. Cell Over Voltage Alarm
     ----------------------------------------------------------------------
     ON = 3.600V, OFF = 3.582V
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellMaxVoltageF, 3.600f))
    {
        if(s->SysAlarmCont[8] < AlarmDelayCnt) { ++s->SysAlarmCont[8]; }
        if(s->SysAlarmCont[8] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.CellVolt_OV = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.CellVolt_OV == 0u)
        {
            s->SysAlarmCont[8] = 0u;
        }
        if(Hyst_Off(s->SysCellMaxVoltageF, 3.582f))
        {
            s->SysAlarmCont[8] = 0u;
            s->SysAlarmReg.bit.CellVolt_OV = 0u;
        }
    }

    /*----------------------------------------------------------------------
     9. Cell Under Voltage Alarm
     ----------------------------------------------------------------------
     ON = 3.000V, OFF = 3.015V
    ----------------------------------------------------------------------*/
    if(Hyst_Off(s->SysCellMinVoltageF, 3.000f))
    {
        if(s->SysAlarmCont[9] < AlarmDelayCnt) { ++s->SysAlarmCont[9]; }
        if(s->SysAlarmCont[9] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.CellVolt_UN = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.CellVolt_UN == 0u)
        {
            s->SysAlarmCont[9] = 0u;
        }
        if(Hyst_On(s->SysCellMinVoltageF, 3.015f))
        {
            s->SysAlarmCont[9] = 0u;
            s->SysAlarmReg.bit.CellVolt_UN = 0u;
        }
    }

    /*----------------------------------------------------------------------
     10. Cell Voltage Imbalance Alarm
     ----------------------------------------------------------------------
     ON = 0.100V, OFF = 0.050V
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellDivVoltageF, 0.100f))
    {
        if(s->SysAlarmCont[10] < AlarmDelayCnt) { ++s->SysAlarmCont[10]; }
        if(s->SysAlarmCont[10] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.CellVolt_BL = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.CellVolt_BL == 0u)
        {
            s->SysAlarmCont[10] = 0u;
        }
        if(Hyst_Off(s->SysCellDivVoltageF, 0.050f))
        {
            s->SysAlarmCont[10] = 0u;
            s->SysAlarmReg.bit.CellVolt_BL = 0u;
        }
    }

    /*----------------------------------------------------------------------
     13. Cell Temperature Imbalance Alarm
     ----------------------------------------------------------------------
     ON = 10.0degC, OFF = 5.0degC
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellDivTemperatureF, 10.0f))
    {
        if(s->SysAlarmCont[13] < AlarmDelayCnt) { ++s->SysAlarmCont[13]; }
        if(s->SysAlarmCont[13] >= AlarmDelayCnt)
        {
            s->SysAlarmReg.bit.CellTemp_BL = 1u;
        }
    }
    else
    {
        if(s->SysAlarmReg.bit.CellTemp_BL == 0u)
        {
            s->SysAlarmCont[13] = 0u;
        }
        if(Hyst_Off(s->SysCellDivTemperatureF, 5.0f))
        {
            s->SysAlarmCont[13] = 0u;
            s->SysAlarmReg.bit.CellTemp_BL = 0u;
        }
    }
}
/******************************************************************************
 * Function : SysFaultCheck
 * Description :
 *  Battery System Fault 상태 검사
 *
 *  - Fault 조건은 100ms 유지 시 발생
 *  - Fault 발생 시 Fault Flag Set
 *  - BPA_Protect_Status = 0x02 수준의 Fault 상태 전송 개념
 *  - Rly Stat = P, N ON 상태에서 Fault flag 전송
 *
 *  호출주기 : 1ms
 ******************************************************************************/
void SysFaultCheck(SystemReg *s)
{
    const Uint16 FaultDelayCnt = 100u;

    /*----------------------------------------------------------------------
     0. Pack Over Current Fault
     ----------------------------------------------------------------------
     Discharge : ON = 400.0A, OFF = 360.0A
     Charge    : ON =  36.0A, OFF =  34.2A
    ----------------------------------------------------------------------*/
    if(s->SysStateReg.bit.SysDisCharMode == 1u)
    {
        if(Hyst_On(s->SysPackCurrentAsbF, 400.0f))
        {
            if(s->SysFalutCont[0] < FaultDelayCnt) { ++s->SysFalutCont[0]; }
            if(s->SysFalutCont[0] >= FaultDelayCnt)
            {
                s->SysFaultReg.bit.PackVCur_OC = 1u;
            }
        }
        else
        {
            if(s->SysFaultReg.bit.PackVCur_OC == 0u)
            {
                s->SysFalutCont[0] = 0u;
            }
            if(Hyst_Off(s->SysPackCurrentAsbF, 360.0f))
            {
                s->SysFalutCont[0] = 0u;
                s->SysFaultReg.bit.PackVCur_OC = 0u;
            }
        }
    }
    else
    {
        if(Hyst_On(s->SysPackCurrentAsbF, 36.0f))
        {
            if(s->SysFalutCont[0] < FaultDelayCnt) { ++s->SysFalutCont[0]; }
            if(s->SysFalutCont[0] >= FaultDelayCnt)
            {
                s->SysFaultReg.bit.PackVCur_OC = 1u;
            }
        }
        else
        {
            if(s->SysFaultReg.bit.PackVCur_OC == 0u)
            {
                s->SysFalutCont[0] = 0u;
            }
            if(Hyst_Off(s->SysPackCurrentAsbF, 34.2f))
            {
                s->SysFalutCont[0] = 0u;
                s->SysFaultReg.bit.PackVCur_OC = 0u;
            }
        }
    }

    /*----------------------------------------------------------------------
     1. Pack SOC High Fault
     ----------------------------------------------------------------------
     ON = 102.0%, OFF = 98.94%
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysSOCF, 102.0f))
    {
        if(s->SysFalutCont[1] < FaultDelayCnt) { ++s->SysFalutCont[1]; }
        if(s->SysFalutCont[1] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.PackVSOC_OV = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.PackVSOC_OV == 0u)
        {
            s->SysFalutCont[1] = 0u;
        }
        if(Hyst_Off(s->SysSOCF, 98.94f))
        {
            s->SysFalutCont[1] = 0u;
            s->SysFaultReg.bit.PackVSOC_OV = 0u;
        }
    }

    /*----------------------------------------------------------------------
     2. Pack SOC Low Fault
     ----------------------------------------------------------------------
     ON = 15.0%, OFF = 15.75%
    ----------------------------------------------------------------------*/
    if(Hyst_Off(s->SysSOCF, 15.0f))
    {
        if(s->SysFalutCont[2] < FaultDelayCnt) { ++s->SysFalutCont[2]; }
        if(s->SysFalutCont[2] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.PackVSOC_UN = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.PackVSOC_UN == 0u)
        {
            s->SysFalutCont[2] = 0u;
        }
        if(Hyst_On(s->SysSOCF, 15.75f))
        {
            s->SysFalutCont[2] = 0u;
            s->SysFaultReg.bit.PackVSOC_UN = 0u;
        }
    }

    /*----------------------------------------------------------------------
     3. Pack Over Voltage Fault
     ----------------------------------------------------------------------
     ON = 54.5V, OFF = 52.8V
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysPackParallelVoltageF, 54.5f))
    {
        if(s->SysFalutCont[3] < FaultDelayCnt) { ++s->SysFalutCont[3]; }
        if(s->SysFalutCont[3] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.PackVolt_OV = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.PackVolt_OV == 0u)
        {
            s->SysFalutCont[3] = 0u;
        }
        if(Hyst_Off(s->SysPackParallelVoltageF, 52.8f))
        {
            s->SysFalutCont[3] = 0u;
            s->SysFaultReg.bit.PackVolt_OV = 0u;
        }
    }

    /*----------------------------------------------------------------------
     4. Pack Under Voltage Fault
     ----------------------------------------------------------------------
     ON = 44.3V, OFF = 46.5V
    ----------------------------------------------------------------------*/
    if(Hyst_Off(s->SysPackParallelVoltageF, 44.3f))
    {
        if(s->SysFalutCont[4] < FaultDelayCnt) { ++s->SysFalutCont[4]; }
        if(s->SysFalutCont[4] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.PackVolt_UN = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.PackVolt_UN == 0u)
        {
            s->SysFalutCont[4] = 0u;
        }
        if(Hyst_On(s->SysPackParallelVoltageF, 46.5f))
        {
            s->SysFalutCont[4] = 0u;
            s->SysFaultReg.bit.PackVolt_UN = 0u;
        }
    }

    /*----------------------------------------------------------------------
     5. Cell Over Temperature Fault
     ----------------------------------------------------------------------
     ON = 52.0degC, OFF = 49.4degC
     기준 : 최대 셀 온도
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellMaxTemperatureF, 52.0f))
    {
        if(s->SysFalutCont[5] < FaultDelayCnt) { ++s->SysFalutCont[5]; }
        if(s->SysFalutCont[5] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.CellTemp_OT = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.CellTemp_OT == 0u)
        {
            s->SysFalutCont[5] = 0u;
        }
        if(Hyst_Off(s->SysCellMaxTemperatureF, 49.4f))
        {
            s->SysFalutCont[5] = 0u;
            s->SysFaultReg.bit.CellTemp_OT = 0u;
        }
    }

    /*----------------------------------------------------------------------
     6. Cell Under Temperature Fault
     ----------------------------------------------------------------------
     Discharge : ON = -15.0degC, OFF = 0.0degC
     Charge    : ON = -10.0degC, OFF = 0.0degC
     기준 : 최소 셀 온도
    ----------------------------------------------------------------------*/
    if(s->SysStateReg.bit.SysDisCharMode == 1u)
    {
        if(Hyst_Off(s->SysCellMinTemperatureF, -15.0f))
        {
            if(s->SysFalutCont[6] < FaultDelayCnt) { ++s->SysFalutCont[6]; }
            if(s->SysFalutCont[6] >= FaultDelayCnt)
            {
                s->SysFaultReg.bit.CellTemp_UT = 1u;
            }
        }
        else
        {
            if(s->SysFaultReg.bit.CellTemp_UT == 0u)
            {
                s->SysFalutCont[6] = 0u;
            }
            if(Hyst_On(s->SysCellMinTemperatureF, 0.0f))
            {
                s->SysFalutCont[6] = 0u;
                s->SysFaultReg.bit.CellTemp_UT = 0u;
            }
        }
    }
    else
    {
        if(Hyst_Off(s->SysCellMinTemperatureF, -10.0f))
        {
            if(s->SysFalutCont[6] < FaultDelayCnt) { ++s->SysFalutCont[6]; }
            if(s->SysFalutCont[6] >= FaultDelayCnt)
            {
                s->SysFaultReg.bit.CellTemp_UT = 1u;
            }
        }
        else
        {
            if(s->SysFaultReg.bit.CellTemp_UT == 0u)
            {
                s->SysFalutCont[6] = 0u;
            }
            if(Hyst_On(s->SysCellMinTemperatureF, 0.0f))
            {
                s->SysFalutCont[6] = 0u;
                s->SysFaultReg.bit.CellTemp_UT = 0u;
            }
        }
    }

    /*----------------------------------------------------------------------
     8. Cell Over Voltage Fault
     ----------------------------------------------------------------------
     ON = 3.630V, OFF = 3.612V
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellMaxVoltageF, 3.630f))
    {
        if(s->SysFalutCont[8] < FaultDelayCnt) { ++s->SysFalutCont[8]; }
        if(s->SysFalutCont[8] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.CellVolt_OV = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.CellVolt_OV == 0u)
        {
            s->SysFalutCont[8] = 0u;
        }
        if(Hyst_Off(s->SysCellMaxVoltageF, 3.612f))
        {
            s->SysFalutCont[8] = 0u;
            s->SysFaultReg.bit.CellVolt_OV = 0u;
        }
    }

    /*----------------------------------------------------------------------
     9. Cell Under Voltage Fault
     ----------------------------------------------------------------------
     ON = 2.950V, OFF = 2.965V
    ----------------------------------------------------------------------*/
    if(Hyst_Off(s->SysCellMinVoltageF, 2.950f))
    {
        if(s->SysFalutCont[9] < FaultDelayCnt) { ++s->SysFalutCont[9]; }
        if(s->SysFalutCont[9] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.CellVolt_UN = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.CellVolt_UN == 0u)
        {
            s->SysFalutCont[9] = 0u;
        }
        if(Hyst_On(s->SysCellMinVoltageF, 2.965f))
        {
            s->SysFalutCont[9] = 0u;
            s->SysFaultReg.bit.CellVolt_UN = 0u;
        }
    }

    /*----------------------------------------------------------------------
     10. Cell Voltage Imbalance Fault
     ----------------------------------------------------------------------
     ON = 0.150V, OFF = 0.100V
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellDivVoltageF, 0.150f))
    {
        if(s->SysFalutCont[10] < FaultDelayCnt) { ++s->SysFalutCont[10]; }
        if(s->SysFalutCont[10] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.CellVolt_BL = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.CellVolt_BL == 0u)
        {
            s->SysFalutCont[10] = 0u;
        }
        if(Hyst_Off(s->SysCellDivVoltageF, 0.100f))
        {
            s->SysFalutCont[10] = 0u;
            s->SysFaultReg.bit.CellVolt_BL = 0u;
        }
    }

    /*----------------------------------------------------------------------
     13. Cell Temperature Imbalance Fault
     ----------------------------------------------------------------------
     ON = 10.0degC, OFF = 5.0degC
    ----------------------------------------------------------------------*/
    if(Hyst_On(s->SysCellDivTemperatureF, 10.0f))
    {
        if(s->SysFalutCont[13] < FaultDelayCnt) { ++s->SysFalutCont[13]; }
        if(s->SysFalutCont[13] >= FaultDelayCnt)
        {
            s->SysFaultReg.bit.CellTemp_BL = 1u;
        }
    }
    else
    {
        if(s->SysFaultReg.bit.CellTemp_BL == 0u)
        {
            s->SysFalutCont[13] = 0u;
        }
        if(Hyst_Off(s->SysCellDivTemperatureF, 5.0f))
        {
            s->SysFalutCont[13] = 0u;
            s->SysFaultReg.bit.CellTemp_BL = 0u;
        }
    }

    /* UnBalPWR Fault : 평가 이후 적용 요청 -> 미적용 */
}

/******************************************************************************
 * Function : SysProtectCheck
 * Description :
 *  Battery System Protect 상태 검사
 *
 *  - Protect 조건은 즉시 발생
 *  - Protect 발생 시 Shut Down
 *  - BPA_Protect_Status = 0x02
 *  - Rly stat = OPEN
 *  - Protection flag 전송
 *
 *  호출주기 : 1ms
 ******************************************************************************/
void SysProtectCheck(SystemReg *s)
{
    /*----------------------------------------------------------------------
     1. Pack Over Current Protect
     ----------------------------------------------------------------------
     Discharge : ON = 500.0A
     Charge    : ON =  40.0A
    ----------------------------------------------------------------------*/
    if(s->SysStateReg.bit.SysDisCharMode == 1u)
    {
        if(s->SysPackCurrentAsbF >= 500.0f)
        {
            s->SysProtectReg.bit.PackVCur_OC = 1u;
        }
    }
    else
    {
        if(s->SysPackCurrentAsbF >= 40.0f)
        {
            s->SysProtectReg.bit.PackVCur_OC = 1u;
        }
    }

    /*----------------------------------------------------------------------
     2. Pack SOC High Protect
     ----------------------------------------------------------------------
     ON = 105.0%
    ----------------------------------------------------------------------*/
    if(s->SysSOCF >= 105.0f)
    {
        s->SysProtectReg.bit.PackVSOC_OV = 1u;
    }

    /*----------------------------------------------------------------------
     3. Pack SOC Low Protect
     ----------------------------------------------------------------------
     ON = 0.0%
    ----------------------------------------------------------------------*/
    if(s->SysSOCF <= 0.0f)
    {
        s->SysProtectReg.bit.PackVSOC_UN = 1u;
    }

    /*----------------------------------------------------------------------
     4. Pack Over Voltage Protect
     ----------------------------------------------------------------------
     ON = 54.8V
    ----------------------------------------------------------------------*/
    if(s->SysPackParallelVoltageF >= 54.8f)
    {
        s->SysProtectReg.bit.PackVolt_OV = 1u;
    }

    /*----------------------------------------------------------------------
     5. Pack Under Voltage Protect
     ----------------------------------------------------------------------
     ON = 34.5V
    ----------------------------------------------------------------------*/
    if(s->SysPackParallelVoltageF <= 34.5f)
    {
        s->SysProtectReg.bit.PackVolt_UN = 1u;
    }

    /*----------------------------------------------------------------------
     6. Cell Over Voltage Protect
     ----------------------------------------------------------------------
     ON = 3.65V
    ----------------------------------------------------------------------*/
    if(s->SysCellMaxVoltageF >= 3.65f)
    {
        s->SysProtectReg.bit.CellVolt_OV = 1u;
    }

    /*----------------------------------------------------------------------
     7. Cell Under Voltage Protect
     ----------------------------------------------------------------------
     ON = 2.30V
    ----------------------------------------------------------------------*/
    if(s->SysCellMinVoltageF <= 2.30f)
    {
        s->SysProtectReg.bit.CellVolt_UN = 1u;
    }

    /*----------------------------------------------------------------------
     8. Cell Voltage Imbalance Protect
     ----------------------------------------------------------------------
     ON = 0.300V
    ----------------------------------------------------------------------*/
    if(s->SysCellDivVoltageF >= 0.300f)
    {
        s->SysProtectReg.bit.CellVolt_BL = 1u;
    }

    /*----------------------------------------------------------------------
     9. Cell Over Temperature Protect
     ----------------------------------------------------------------------
     ON = 55.0degC
     기준 : 최대 셀 온도
    ----------------------------------------------------------------------*/
    if(s->SysCellMaxTemperatureF >= 55.0f)
    {
        s->SysProtectReg.bit.CellTemp_OT = 1u;
    }

    /*----------------------------------------------------------------------
     10. Cell Under Temperature Protect
     ----------------------------------------------------------------------
     Discharge : ON = -20.0degC
     Charge    : ON = -15.0degC
     기준 : 최소 셀 온도
    ----------------------------------------------------------------------*/
    if(s->SysStateReg.bit.SysDisCharMode == 1u)
    {
        if(s->SysCellMinTemperatureF <= -20.0f)
        {
            s->SysProtectReg.bit.CellTemp_UT = 1u;
        }
    }
    else
    {
        if(s->SysCellMinTemperatureF <= -15.0f)
        {
            s->SysProtectReg.bit.CellTemp_UT = 1u;
        }
    }

    /*----------------------------------------------------------------------
     11. Cell Temperature Imbalance Protect
     ----------------------------------------------------------------------
     ON = 15.0degC
    ----------------------------------------------------------------------*/
    if(s->SysCellDivTemperatureF >= 15.0f)
    {
        s->SysProtectReg.bit.CellTemp_BL = 1u;
    }

    /*----------------------------------------------------------------------
     12. Relay Error Protect
     ----------------------------------------------------------------------
     INIT/STANDBY 상태에서 AUX 입력 ON -> 릴레이 이상
    ----------------------------------------------------------------------*/
    if((s->SysMachine == INIT) || (s->SysMachine == STANDBY))
    {
        if((s->SysDigitalInputReg.bit.NAUX == 1u) ||
           (s->SysDigitalInputReg.bit.PAUX == 1u))
        {
            s->SysProtectReg.bit.PackRly_Err = 1u;
        }
    }

    /*----------------------------------------------------------------------
     13. ISOSPI Error Protect
     ----------------------------------------------------------------------
     ON = 에러 카운트 210 이상
    ----------------------------------------------------------------------*/
    if(s->SlaveISOSPIErrReg.Word.DataL >= 210u)
    {
        s->SysProtectReg.bit.PackIOSPI_Err = 1u;
    }

    /*----------------------------------------------------------------------
     14. CT CAN Error Protect
     ----------------------------------------------------------------------
     ON = 1000ms 이상 통신 끊김
    ----------------------------------------------------------------------*/
    s->CTCANErrCheck++;
    if(s->CTCANErrCheck >= 1000u)
    {
        s->SysProtectReg.bit.PackCTCAN_Err = 1u;
    }

    /*----------------------------------------------------------------------
     15. Charger CAN Error Protect
     ----------------------------------------------------------------------
     Charge Mode 에서 1000ms 이상 통신 끊김
     VCU CAN Protect 는 미적용
    ----------------------------------------------------------------------*/
    if(s->SysStateReg.bit.SysDisCharMode == 0u)
    {
        s->CHACANErrCheck++;
        if(s->CHACANErrCheck >= 1000u)
        {
            s->SysProtectReg.bit.PackCharCAN_Err = 1u;
        }
    }

    /* ISOReg Protect : 미적용 */
    /* UnBalPWR Protect : 평가 이후 적용 요청 -> 미적용 */
}
int float32ToInt(float32 Vaule, Uint32 Num)
{
    Uint32 intVaule=0;
    intVaule = roundf(Vaule*10)/10;

    return (Uint32)intVaule;
}
void SysDigitalInput(SystemReg *sys)
{
    if(IDSW00==1)
    {
        sys->IDSWReg.bit.SW00=0;
    }
    else
    {
        sys->IDSWReg.bit.SW00=1;
    }
    if(IDSW01==1)
    {
        sys->IDSWReg.bit.SW01=0;
    }
    else
    {
        sys->IDSWReg.bit.SW01=1;
    }
/*
    if(IDSW02==1)
    {
        sys->IDSWReg.bit.SW02=0;
    }
    else
    {
        sys->IDSWReg.bit.SW02=1;
    }
    */
    if(IDSW03==1)
    {
        sys->IDSWReg.bit.SW03=0;
    }
    else
    {
        sys->IDSWReg.bit.SW03=1;
    }
    if(CANRX0INT==0)
    {
        sys->SysDigitalInputReg.bit.CANRX0=1;
    }
    else
    {
        sys->SysDigitalInputReg.bit.CANRX0=0;
    }
    if(CANRX1INT==0)
    {
        sys->SysDigitalInputReg.bit.CANRX1=1;
    }
    else
    {
        sys->SysDigitalInputReg.bit.CANRX1=0;
    }

    if(PRlyState==0)
    {
        sys->SysDigitalInputReg.bit.PAUX=1;
    }
    else
    {
        sys->SysDigitalInputReg.bit.PAUX=0;
    }
    if(NRlyState==0)
    {
        sys->SysDigitalInputReg.bit.NAUX=1;
    }
    else
    {
        sys->SysDigitalInputReg.bit.NAUX=0;
    }
    if(PRORlyState==0)
    {
        sys->SysDigitalInputReg.bit.killSW=1;
    }
    else
    {
        sys->SysDigitalInputReg.bit.killSW=0;
    }
/*    if(EMGSWDI==0)
    {
        sys->SysDigitalInputReg.bit.EMGSWStauts=1;
    }
    else
    {
        sys->SysDigitalInputReg.bit.EMGSWStauts=0;
    }
*/


}
void SysDigitalOutput(SystemReg *sys)
{
    if(sys->SysDigitalOutPutReg.bit.NRlyOUT==1)
    {
        NRlyOn;
    }
    else
    {
        NRlyOff;
    }
    if(sys->SysDigitalOutPutReg.bit.ProRlyOUT==1)
    {
        PRORlyOn;
    }
    else
    {
        PRORlyOff;
    }
    if(sys->SysDigitalOutPutReg.bit.PRlyOUT==1)
    {
        PRlyOn;
    }
    else
    {
        PRlyOff;
    }
/*
    if(sys->SysDigitalOutPutReg.bit.PWRLAMPOUT==1)
    {
        PWRLAMPOn;
    }
    else
    {
        sys->PWRLAMPCount++;
        if(sys->PWRLAMPCount>1200)
        {
            PWRLAMPTog;
            sys->PWRLAMPCount=0;
        }
    }
*/
    if(sys->SysDigitalOutPutReg.bit.LEDAlarmOUT==1)
    {
        sys->LEDFaultCount++;
        if(sys->LEDFaultCount>1200)
        {
            LEDFault_T;
            sys->LEDFaultCount=0;
        }
    }
    if(sys->SysDigitalOutPutReg.bit.LEDProtectOUT==1)
    {
        sys->LEDFaultCount++;
        if(sys->LEDFaultCount>200)
        {
            LEDFault_T;
            sys->LEDFaultCount=0;
        }
    }
    if((sys->SysDigitalOutPutReg.bit.LEDAlarmOUT==0)&&(sys->SysDigitalOutPutReg.bit.LEDProtectOUT==0))
    {
        LEDFault_H;
    }
    if(sys->SysDigitalOutPutReg.bit.PWRHOLD==1)
    {
        LatchSetRlyON;
        LatchResetRlyON;
    }
    else
    {
        LatchSetRlyOFF;
        LatchResetRlyOFF;
    }
}
void TimerinitHandle(TimerReg *timer)
{
  timer->state = TIMER_STATE_IDLE;
  timer->TimeCount = 0;
  timer->Start=0;
  timer->Stop=0;
  timer->OutState=0;
  timer->Reset=0;
  timer->TimerVaule=0;
}
void ProtectRelayTimerHandle(TimerReg *timer)
{
  switch (timer->state)
  {
    case TIMER_STATE_IDLE:
      // 타이머 시작
      if (timer->Start==1)
      {
        timer->state = TIMER_STATE_RUNNING;
      }
      if (timer->Reset==1)
      {
         timer->state = TIMER_STATE_CLEAR;
      }
      break;
    case TIMER_STATE_RUNNING:
      // 타이머 만료 확인
      if (timer->TimeCount >= timer->TimerVaule)
      {
        timer->state = TIMER_STATE_EXPIRED;
      }
      // 타이머 증가
      timer->TimeCount++;
    break;
    case TIMER_STATE_EXPIRED:
         // 타이머 만료 처리
         timer->OutState = 1;
         // 타이머 재시작
         if (timer->Reset==1)
         {
            timer->state = TIMER_STATE_CLEAR;
         }
    break;
    case TIMER_STATE_CLEAR:
         timer->state = TIMER_STATE_IDLE;
         timer->TimeCount = 0;
         timer->Start=0;
         timer->Stop=0;
         timer->OutState=0;
         timer->TimerVaule=0;
         timer->Reset=0;
    break;
  }
}

/******************************************************************************
 * @brief   PWR Hold 제어 함수
 *
 * @details
 *  본 함수는 배터리 충전 또는 방전 종료 후, 외부 전원 스위치(KillSW)가 OFF
 *  되더라도 일정 시간 동안 BMS 전원을 유지하여 셀 밸런싱 수행 시간을 확보하기
 *  위한 PWR Hold 기능을 수행한다.
 *
 *  주요 기능은 다음과 같다.
 *
 *  1. KillSW 1→0 전환(Falling Edge) 시 Hold 시작
 *  2. 셀 전압 편차(ΔV)가 50mV 초과일 경우 Hold 유지
 *  3. 셀 전압 편차가 50mV 이하로 안정화되면 Hold 종료
 *  4. 최대 4시간(14400초) 초과 시 Hold 종료
 *  5. Protect 종합 상태 발생 시 즉시 종료
 *
 *  이상 케이스 대응 기능:
 *  - ΔV < 0 또는 ΔV > 500mV 시 종료
 *  - 최소 셀 전압 2.8V 미만 시 종료
 *  - 최소 Hold 유지 시간 5초 보장
 *
 * @note
 *  - 본 함수는 반드시 1초 주기로 호출되어야 한다.
 *
 * @param   P : SystemReg 구조체 포인터
 *
 * @return  None
 ******************************************************************************/

void PWRHoldHandle(SystemReg *P)
{
    /* 이전 KillSW 상태 저장 (Falling Edge 검출용) */
    static Uint16 killSwPrevU16 = 1u;

    /* 최초 1회 초기화 플래그 */
    static Uint16 pwrHoldInitU16 = 0u;

    /* Hold 유지 시간 카운터 (1초 주기 기준) */
    static Uint32 holdTimerU32 = 0u;

    /**********************************************************************
     * 0. 최초 1회 초기화
     **********************************************************************/
    if (pwrHoldInitU16 == 0u)
    {
        killSwPrevU16 = P->SysDigitalInputReg.bit.killSW;
        pwrHoldInitU16 = 1u;
    }

    /**********************************************************************
     * 1. KillSW Falling Edge 검출 (1 → 0)
     **********************************************************************/
    if ((killSwPrevU16 == 1u) && (P->SysDigitalInputReg.bit.killSW == 0u))
    {
        holdTimerU32 = 0u;
        P->SysStateReg.bit.PwrHoldState = 1u;
    }

    /* 현재 KillSW 상태 저장 */
    killSwPrevU16 = P->SysDigitalInputReg.bit.killSW;

    /**********************************************************************
     * 2. KillSW ON → Hold 종료
     **********************************************************************/
    if (P->SysDigitalInputReg.bit.killSW == 1u)
    {
        P->SysStateReg.bit.PwrHoldState = 0u;
        holdTimerU32 = 0u;
    }
    else
    {
        /******************************************************************
         * 3. KillSW OFF 상태
         ******************************************************************/
        if (P->SysStateReg.bit.PwrHoldState == 1u)
        {
            /**************************************************************
             * 3.1 Protect 발생 → 즉시 종료
             **************************************************************/
            if (P->SysStateReg.bit.SysPrtct != 0u)
            {
                P->SysStateReg.bit.PwrHoldState = 0u;
            }

            /**************************************************************
             * 3.2 셀 상태 이상 → 종료 (LFP 기준)
             **************************************************************/
            else if ((P->SysCellDivVoltageF < 0.0F) ||
                     (P->SysCellDivVoltageF > 0.5F) ||
                     (P->SysCellMinVoltageF < 2.8F))
            {
                P->SysStateReg.bit.PwrHoldState = 0u;
            }
            else
            {
                /**********************************************************
                 * 3.3 타이머 증가 (1초 주기)
                 **********************************************************/
                if (holdTimerU32 < 14400u)
                {
                    holdTimerU32++;
                }
                else
                {
                    /* 4시간 초과 → 종료 */
                    P->SysStateReg.bit.PwrHoldState = 0u;
                }

                /**********************************************************
                 * 3.4 최소 유지 시간 (5초)
                 **********************************************************/
                if (P->SysStateReg.bit.PwrHoldState == 1u)
                {
                    if (holdTimerU32 < 5u)
                    {
                        /* 유지 */
                    }
                    /******************************************************
                     * 3.5 정상 종료 조건
                     ******************************************************/
                    else if (P->SysCellDivVoltageF <= 0.05F)
                    {
                        P->SysStateReg.bit.PwrHoldState = 0u;
                    }
                    else
                    {
                        /* 유지 */
                    }
                }
            }
        }
        else
        {
            /* Hold 비활성 시 타이머 초기화 */
            holdTimerU32 = 0u;
        }
    }

}
void PWRRlyHoldHandle(SystemReg *p)
{
    static Uint16 chgEndLatchU16 = 0u; /* 충전 종료 래치 : 충전기 분기 이탈(분리/통신 단절) 시 해제 */
    Uint16 holdU16;                    /* PwrHoldState 최종값 (로컬 계산 후 1회만 대입) */
    Uint16 socHoldU16;                 /* SOC 보정 대기 중 전원 유지 요청 */

    if (p == (void *)0)
    {
        return;
    }
    socHoldU16 = SocHoldReqU16; /* main.c에서 먼저 실행한 SOC 보정 결과 (주기 내 값 고정) */
    /*--------------------------------------------------------------
     * 1. Charger 우선 제어
     * 조건 : Charger EN = 1 && CHA 통신 정상
     *--------------------------------------------------------------*/
    if ((p->SysStateReg.bit.ChargerWakeUpIn == 1u) && (p->SysStateReg.bit.CHAComStatus == 1u))
    {
        /* 충전기 연결 중에는 충전 경로 확보를 위해 릴레이 ON 유지 */
        p->SysStateReg.bit.WakeUpOut = 1u;
        holdU16 = 1u; /* 로컬에서 계산 : ISR이 중간값을 읽지 못하도록 공유변수에 먼저 쓰지 않음 */
        // TODO : [검증] SOC 100% + 전류 9.6A(또는 충전기 2A) 종단으로 충전 마무리 확인
        /* 충전 종료 강제 조건 : SOC && 충전전류 임계 (매크로로 튜닝) */
        /* 충전 종료 조건 성립 시 래치 (충전기 분기를 벗어날 때까지 유지 → 100% 경계 흔들림에도 Hold 재진입 방지) */
        if ((p->SysSOCF >= CHARGE_END_SOC) && (p->SysPackCurrentAsbF <= CHARGE_END_CURRENT))
        {
            chgEndLatchU16 = 1u;
        }

        if (chgEndLatchU16 == 1u)
        {
            p->SysStateReg.bit.BSACHAEnable = 0u;
            /* 셀 편차 정상(<=0.05V) 또는 Hold 대기시간 초과 시 Hold 해제 */
            if ((p->SysCellDivVoltageF <= 0.05F) || (p->PwrHoldCount > 14400u))
            {
                holdU16 = 0u;
            }
        }
        else if ((p->SysPackParallelVoltageF <= (p->TargetPackVoltF - 1.5F)) && (p->SysSOCF < 98.0F))
        {
            /* 정상 충전 중 : 충전 활성 */
            p->SysStateReg.bit.BSACHAEnable = 1u;
        }

        p->SysStateReg.bit.PwrHoldState = holdU16; /* PwrHoldState 단일 대입 (레이스 방지) */
        return;
    }
    chgEndLatchU16 = 0u; /* 충전기 분기 이탈 : 충전 종료 래치 해제 */
    /*--------------------------------------------------------------
     * 2. VCU 통신 정상
     * 조건 :
     * - ChargerWakeUpIn = 0 (충전기 OFF)
     *   또는
     * - CHAComStatus = 0 (충전기 통신 비정상)
     *
     * 즉, Charger 우선 제어 조건이 아니므로
     * VCU 기준으로 PWRRly / PWRHoldRly를 판단
     *--------------------------------------------------------------*/
    if (p->SysStateReg.bit.VCUComStatus == 1u)
    {
        if (p->SysStateReg.bit.killSW == 1u)
        {
            p->SysStateReg.bit.WakeUpOut = 1u;
            p->SysStateReg.bit.PwrHoldState = 1u;
        }
        else
        {
            /* 차량 IGS ON 요청 : RlyOFF = 0 */
            if (p->SysStateReg.bit.VCUWakeUpIn == 0u)
            {
                p->SysStateReg.bit.WakeUpOut = 1u;
                p->SysStateReg.bit.PwrHoldState = 1u;
            }
            /* 차량 IGS OFF 요청 : RlyOFF = 1 */
            else
            {
                p->SysStateReg.bit.WakeUpOut = 0u;

                if (socHoldU16 == 1u)
                {
                    p->SysStateReg.bit.PwrHoldState = 1u;
                }
                else if ((p->SysCellDivVoltageF <= 0.05F) || (p->SysCellMinVoltageF < 2.8F))
                {
                    /* 편차 정상, 또는 최소 셀 2.8V 미만(밸런싱 불가) → 전원 유지 불필요 */
                    p->SysStateReg.bit.PwrHoldState = 0u;
                }
                else
                {
                    if (p->PwrHoldCount > 14400u)
                    {
                        p->SysStateReg.bit.PwrHoldState = 0u;
                    }
                    else
                    {
                        p->SysStateReg.bit.PwrHoldState = 1u;
                    }
                }
            }
        }
    }
    /*--------------------------------------------------------------
     * 3. VCU 통신 비정상
     *--------------------------------------------------------------*/
    else
    {
        if (p->SysStateReg.bit.killSW == 1u)
        {
            p->SysStateReg.bit.WakeUpOut = 1u;
            p->SysStateReg.bit.PwrHoldState = 1u;
        }
        else
        {
            p->SysStateReg.bit.WakeUpOut = 0u;

            if (socHoldU16 == 1u)
            {
                p->SysStateReg.bit.PwrHoldState = 1u;
            }
            else if ((p->SysCellDivVoltageF <= 0.05F) || (p->SysCellMinVoltageF < 2.8F))
            {
                /* 편차 정상, 또는 최소 셀 2.8V 미만(밸런싱 불가) → 전원 유지 불필요 */
                p->SysStateReg.bit.PwrHoldState = 0u;
            }
            else
            {
                if (p->PwrHoldCount > 14400u)
                {
                    p->SysStateReg.bit.PwrHoldState = 0u;
                }
                else
                {
                    p->SysStateReg.bit.PwrHoldState = 1u;
                }
            }
        }
    }
}
