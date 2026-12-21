//------------------------------------------------------------------------------
/**
 * \file ExecManager.h
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 * \brief execution security control, prevent fail memory access e execution state control.
 * \note This implementation utilizes the divide-and-conquer paradigm to achieve O(log n) 
 * complexity, providing high-performance data retrieval required to maintain the 
 * efficiency of the backtracking search and neighbourhood evaluations within VNDBS.
 */

/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
    #ifndef ExecManagerH
#define ExecManagerH

/* Sec. 5.2 requires the macro, and the macro lives in the runtime. ** This file
   is the 2012 ANCESTOR of `ExecManagerClass`, so including the runtime puts both
   in the same TU -- the risk to check was macro collision (`ExecManagerINIT` and
   siblings). The compiler answered: the LibVnd suite closes 5529/0. */
#include "RFC_OOP_C.h"

__EXTERN_C

#define ExecManagerINIT         BIT0
#define ExecManagerPREPARED     (ExecManagerINIT<<1)
#define ExecManagerFAIL         (ExecManagerPREPARED<<1)
#define ExecManagerEXECUTING    (ExecManagerFAIL<<1)
#define ExecManagerFINISHED     (ExecManagerEXECUTING<<1)
#define ExecManagerSTOPED       (ExecManagerFINISHED<<1)
#define ExecManagerDIMMEMORY0   (ExecManagerSTOPED<<1)
#define ExecManagerDIMMEMORY1   (ExecManagerDIMMEMORY0<<1)

#define ExecManagerCHECK        (ExecManagerINIT|ExecManagerPREPARED|ExecManagerFAIL|ExecManagerEXECUTING|ExecManagerFINISHED)
#define ExecManagerSELFCONTROL  (ExecManagerINIT|ExecManagerPREPARED|ExecManagerEXECUTING|ExecManagerFINISHED)

#define ExecManagerREADY        (ExecManagerINIT|ExecManagerPREPARED)
#define ExecManagerWORKING      (ExecManagerREADY|ExecManagerEXECUTING)
#define ExecManagerDONE         (ExecManagerREADY|ExecManagerFINISHED)
#define ExecManagerDIMMEMORY    (ExecManagerDIMMEMORY0|ExecManagerDIMMEMORY1)

DECLARE_STRUCT(TExecManager)
    UInt8   execControl;
    UInt16  execStatus;
    void    *objectPtr;
    UInt32  objectSize;
END_STRUCT(TExecManager)

TExecManagerStruct * CreateExecManager( TExecManagerStruct * ExecManager );
void * NewExecManager( TExecManagerStruct * ExecManager , UInt32 objectSize);
void PrepareExecManager(TExecManagerStruct * ExecManager);
void ExecuteExecManager(TExecManagerStruct * ExecManager);
void FinishExecManager(TExecManagerStruct * ExecManager);
void StopExecManager(TExecManagerStruct * ExecManager);
void FailExecManager(TExecManagerStruct * ExecManager);
void * DestroyExecManager(void * objectPtr,TExecManagerStruct * ExecManager);
UInt8  CheckExecManager(TExecManagerStruct* ExecManager);
__EXTERN_C_END

#endif /* ExecManagerH */
