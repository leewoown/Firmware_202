/* ==============================================================================
System Name:  �����ڵ��� ���� ������ 80V

File Name:		PARAMETER.H

Description:	����
          	    Orientation Control for a Three Phase AC Induction Motor. 

Originator:		Digital control systems Group - Texas Instruments

Note: In this software, the default inverter is supposed to be DMC1500 board.
=====================================================================================
 History:
-------------------------------------------------------------------------------------
 04-15-2005	Version 3.20
=================================================================================  */

//#include "F2806x_Cla_typedefs.h"// F2806x CLA Type definitions
//#include "F2806x_Device.h"      // F2806x Headerfile Include File
//#include "F2806x_Examples.h"    // F2806x Examples Include File
//#include "DSP28x_Project.h"

#ifndef BAT_Algorithm_H
#define BAT_Algorithm_H

#include "F2806x_Cla_typedefs.h"// F2806x CLA Type definitions
#include "F2806x_Device.h"      // F2806x Headerfile Include File
#include "F2806x_Examples.h"    // F2806x Examples Include File
#include "DSP28x_Project.h"

#define Kokam100Ah            0
#define Kokam60Ah             0
#define FarasisP52Ah          0
#define Frey60Ah              0
#define EVE24060Ah            1

#define C_SocInitCTVaule      2.5
#define C_SocCumulativeTime   0.00027778 //1/3600
#define C_CTSampleTime        0.05
#define C_SocSamPleCount      50


#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
/*
 *  Frey60Ah
 */
#if Frey60Ah
#define LFP_VOLT_A_BOT   3.030
#define LFP_VOLT_A_TOP   3.215

#define LFP_VOLT_B_BOT   3.215
#define LFP_VOLT_B_TOP   3.285

#define LFP_VOLT_C_BOT   3.285
#define LFP_VOLT_C_TOP   3.287

#define LFP_VOLT_D_BOT   3.287
#define LFP_VOLT_D_TOP   3.310

#define LFP_VOLT_E_BOT   3.310
#define LFP_VOLT_E_TOP   3.340

#define LFP_VOLT_F_BOT   3.340
#define LFP_VOLT_F_TOP   3.345

#define LFP_VOLT_G_BOT   3.345
#define LFP_VOLT_G_TOP   3.350

#define LFP_VOLT_H_BOT   3.350
#define LFP_VOLT_H_TOP   3.400

typedef enum
{
  SOC_STATE_IDLE,
  SOC_STATE_RUNNING,
  SOC_STATE_Save,
  SOC_STATE_CLEAR
} SoCState;
struct SoCSate_BIT
{       // bits   description
   unsigned int     CalMeth         :1; // 0
   unsigned int     State01         :1; // 1
   unsigned int     State02         :1; // 2
   unsigned int     State03         :1; // 3
   unsigned int     State04         :1; // 4
   unsigned int     State05         :1; // 5
   unsigned int     State06         :1; // 6
   unsigned int     State07         :1; // 7
   unsigned int     State08         :1; // 8
   unsigned int     State09         :1; // 9
   unsigned int     State10         :1; // 10
   unsigned int     State11         :1; // 11
   unsigned int     State12         :1; // 12
   unsigned int     State13         :1; // 13
   unsigned int     State14         :1; // 14
   unsigned int     State15         :1; // 15
};
union SoCState_REG
{
   unsigned int     all;
   struct SoCSate_BIT bit;
};
typedef struct
{
  /*
   *
   */
  unsigned int CTCount;
  unsigned int SysTime;
  SoCState state;
  float32 SysSOCdtF;
  float32 SysSoCCTF;
  float32 SysSoCCTAbsF;
  float32 SysPackAhNewF;
  float32 SysPackAhOldF;
  float32 SysPackAhF;
  float32 SysPackSOCBufF1;
  float32 SysPackSOCBufF2;
  float32 SysPackSOCF;


  /*
   *
   */
  float32  AVGXF;
  float32  SOCX4InF;
  float32  SOCX3InF;
  float32  SOCX2InF;
  float32  SOCX1InF;

  float32  SOCX4OutF;
  float32  SOCX3OutF;
  float32  SOCX2OutF;
  float32  SOCX1OutF;
/*
 *
 */
  float32  SOCX4InFAZore;
  float32  SOCX3InFAZore;
  float32  SOCX2InFAZore;
  float32  SOCX1InFAZore;
  float32  SOCX4OutFAZore;
  float32  SOCX3OutFAZore;
  float32  SOCX2OutFAZore;
  float32  SOCX1OutFAZore;
  Uint16   AZoreCalCout;



  float32  SOCX4InFBZore;
  float32  SOCX3InFBZore;
  float32  SOCX2InFBZore;
  float32  SOCX1InFBZore;
  float32  SOCX4OutFBZore;
  float32  SOCX3OutFBZore;
  float32  SOCX2OutFBZore;
  float32  SOCX1OutFBZore;
  Uint16   BZoreCalCout;


  float32  SOCX4InFCZore;
  float32  SOCX3InFCZore;
  float32  SOCX2InFCZore;
  float32  SOCX1InFCZore;
  float32  SOCX4OutFCZore;
  float32  SOCX3OutFCZore;
  float32  SOCX2OutFCZore;
  float32  SOCX1OutFCZore;
  Uint16   CZoreCalCout;

  float32  SOCX4InFDZore;
  float32  SOCX3InFDZore;
  float32  SOCX2InFDZore;
  float32  SOCX1InFDZore;
  float32  SOCX4OutFDZore;
  float32  SOCX3OutFDZore;
  float32  SOCX2OutFDZore;
  float32  SOCX1OutFDZore;
  Uint16   DZoreCalCout;
  Uint16   EZoreCalCout;
  Uint16   FZoreCalCout;
  Uint16   GZoreCalCout;
  Uint16   HZoreCalCout;


  float32  SOCX4InFEZore;
  float32  SOCX3InFEZore;
  float32  SOCX2InFEZore;
  float32  SOCX1InFEZore;
  float32  SOCX4OutFEZore;
  float32  SOCX3OutFEZore;
  float32  SOCX2OutFEZore;
  float32  SOCX1OutFEZore;



  float32  SOCbufF;
  float32  SysSocInitF;
  float32  CellAgvVoltageF;




  union SoCState_REG SoCStateRegs;
} SocReg;
#endif

#if EVE24060Ah
// TODO: Implement Hermite interpolation for SOC calculation

//#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x))
//#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

// #define V_MIN     2.899f
// #define V_Soc00   2.900f
// #define V_Soc20   3.279f
// #define V_Soc40   3.304f
// #define V_Soc60   3.320f
// #define V_Soc80   3.341f
// #define V_Soc100  3.451f
// #define V_MAX     3.441f


// // ������ SOC = a*V + b (25��C Charge)
// #define A1  52.770f
// #define B1 (-153.033f)   // [2.9000, 3.2790]
// #define A2  800.000f
// #define B2 (-2603.200f)  // [3.2790, 3.3040]
// #define A3  1250.000f
// #define B3 (-4090.000f)  // [3.3040, 3.3200]
// #define A4  952.381f
// #define B4 (-3103.905f)  // [3.3200, 3.3410]
// #define A5  181.818f
// #define B5 (-527.454f)   // [3.3410, 3.4510]


// // Hermite 3�� (����3: 40~60%)
// // ������: (V0,S0)=(3.2960,40), (V1,S1)=(3.3059,60)
// // ������ dS/dV: m0=����2 ����, m1=����4 ����
// #define H_V0  3.2960f
// #define H_S0  40.0f
// #define H_V1  3.3059f
// #define H_S1  60.0f
// #define H_M0  392.156863f
// #define H_M1  766.283525f

/* ==== EVE LF230 SOC-OCV table ====
 * Display SOC = (Physical SOC - 10) / 80 * 100   (DoD 80%)
 * Flat zone (small change):  Disp SOC 25% ~ 93.75%   -> use NVR
 * Sharp zone (big change):   Disp SOC 0% ~ 25% and 93.75% ~ 100%   -> use OCV
 */
typedef struct
{
    float32 ocv;       /* Cell OCV (V) */
    float32 dispSoc;   /* Display SOC (%) */
} OCVPoint;

#define OCV_TABLE_SIZE      17

/* OCV points */
#define V_DispSoc0F         3.160f   /* Disp 0%      = Phys 10% = Empty */
#define V_FlatStartF        3.295f   /* Disp 25%     = Phys 30% = Flat starts */
#define V_FlatEndF          3.340f   /* Disp 93.75%  = Phys 85% = Flat ends */
#define V_DispSoc100F       3.360f   /* Disp 100%    = Phys 90% = Full */

extern const OCVPoint EVE_LF230_OCV_TABLE[OCV_TABLE_SIZE];


typedef enum
{
  SOC_STATE_INIT,      /* 0: boot register init */
  SOC_STATE_ZONE,      /* 1: deciding zone (OCV/NVR) */
  SOC_STATE_SOSINIT,   /* 2: setting first SOC (OCV calc or NVR read) */
  SOC_STATE_RUN,       /* 3: normal run (integrate / wait) */
} SoCState;
struct SoCSate_BIT
{       // bits   description
  unsigned int     INITOK         :1; // 0
  unsigned int     CalMeth         :1; // 1
  unsigned int     State02         :1; // 2
  unsigned int     State03         :1; // 3
  unsigned int     State04         :1; // 4
  unsigned int     State05         :1; // 5
  unsigned int     State06         :1; // 6
  unsigned int     State07         :1; // 7
  unsigned int     State08         :1; // 8
  unsigned int     State09         :1; // 9
  unsigned int     State10         :1; // 10
  unsigned int     State11         :1; // 11
  unsigned int     State12         :1; // 12
  unsigned int     State13         :1; // 13
  unsigned int     State14         :1; // 14
  unsigned int     State15         :1; // 15
};
union SoCState_REG
{
    unsigned int     all;
    struct SoCSate_BIT bit;
};

typedef struct
{
    /*
     *
     */
    unsigned int CTCount;
    unsigned int SysTime;
    SoCState state;
    float32 SysSOCdtF;
    float32 SysSoCCTF;
    float32 SysSoCCTAbsF;
    float32 SysPackAhNewF;
    float32 SysPackAhOldF;
    float32 SysPackAhF;
    float32 SysPackSOCBufF1;
    float32 SysPackSOCBufF2;
    float32 SysPackSOCF;


     /*
      *
      */
      float32  AVGXF;
      float32  SOCX4InF;
      float32  SOCX3InF;
      float32  SOCX2InF;
      float32  SOCX1InF;

      float32  SOCX4OutF;
      float32  SOCX3OutF;
      float32  SOCX2OutF;
      float32  SOCX1OutF;
      /*
       *
       */
      float32  SOCX4InFAZore;
      float32  SOCX3InFAZore;
      float32  SOCX2InFAZore;
      float32  SOCX1InFAZore;
      float32  SOCX4OutFAZore;
      float32  SOCX3OutFAZore;
      float32  SOCX2OutFAZore;
      float32  SOCX1OutFAZore;
      Uint16   AZoreCalCout;



      float32  SOCX4InFBZore;
      float32  SOCX3InFBZore;
      float32  SOCX2InFBZore;
      float32  SOCX1InFBZore;
      float32  SOCX4OutFBZore;
      float32  SOCX3OutFBZore;
      float32  SOCX2OutFBZore;
      float32  SOCX1OutFBZore;
      Uint16   BZoreCalCout;


      float32  SOCX4InFCZore;
      float32  SOCX3InFCZore;
      float32  SOCX2InFCZore;
      float32  SOCX1InFCZore;
      float32  SOCX4OutFCZore;
      float32  SOCX3OutFCZore;
      float32  SOCX2OutFCZore;
      float32  SOCX1OutFCZore;
      Uint16   CZoreCalCout;

      float32  SOCX4InFDZore;
      float32  SOCX3InFDZore;
      float32  SOCX2InFDZore;
      float32  SOCX1InFDZore;
      float32  SOCX4OutFDZore;
      float32  SOCX3OutFDZore;
      float32  SOCX2OutFDZore;
      float32  SOCX1OutFDZore;
      Uint16   DZoreCalCout;
      Uint16   EZoreCalCout;
      Uint16   FZoreCalCout;
      Uint16   GZoreCalCout;
      Uint16   HZoreCalCout;


      float32  SOCX4InFEZore;
      float32  SOCX3InFEZore;
      float32  SOCX2InFEZore;
      float32  SOCX1InFEZore;
      float32  SOCX4OutFEZore;
      float32  SOCX3OutFEZore;
      float32  SOCX2OutFEZore;
      float32  SOCX1OutFEZore;
      float32  SOCbufF;
      float32  SysSocInitF;
      float32  CellAgvVoltageF;
      union SoCState_REG SoCStateRegs;
} SocReg;

/* SOC 보정 통합 함수 */
#define SOC_REST_WAIT_SEC   600u   /* 종료 후 휴지 대기 10분 */
#define SOC_NVR_FLUSH_SEC   2u     /* 플래그 NVR 저장 완료 대기(주기 저장 1회 이상) */
#define SOC_FULL_PACK_V      50.4F /* SOC 100% 재설정 팩 전압 문턱 (V) */
#define SOC_FULL_CUR_ON_A    9.0F  /* 이 전류 이하가 되면 유지시간 카운트 시작 (A) */
#define SOC_FULL_CUR_OFF_A   10.0F /* 이 전류 초과 시 카운트 초기화 (A, 히스테리시스) */
#define SOC_FULL_HOLD_TICK   600u  /* 유지시간 60초 (NVR 주기 저장 틱 ~100ms x 600) */
Uint16 SocAdjustHandle(SystemReg *p, SocReg *soc);   /* 반환 1 = 전원 유지 */

#endif


#endif  // end of PARAMETER.H definition


//===========================================================================
// No more.
//===========================================================================
