/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "ExecManager.h"

TExecManagerStruct * CreateExecManager( TExecManagerStruct * ExecManager )
{
    if ( !ExecManager )
    {
        return(NULL);
    }
    setmem(ExecManager, sizeof(TExecManagerStruct), 0);
    ExecManager->execStatus = ExecManagerINIT;
    ExecManager->execControl = ExecManagerSELFCONTROL;
    
    return(ExecManager);
}

//------------------------------------------------------------------------------
void * NewExecManager( TExecManagerStruct * ExecManager , UInt32 objectSize)
{
    if ( !CreateExecManager( ExecManager ) )
    {
        return(NULL);
    }
    if ((ExecManager->objectPtr = ALLOC_MEMORY(objectSize)) == NULL)
    {
        return(NULL);
    }
    ExecManager->execStatus |= ExecManagerDIMMEMORY;
    
    return(ExecManager->objectPtr);
}

//------------------------------------------------------------------------------
void PrepareExecManager(TExecManagerStruct * ExecManager)
{
    if (!ExecManager )
    {
        return;
    }
    if (ExecManager->execControl != ExecManagerSELFCONTROL)
    {
        return;
    }
    ExecManager->execStatus |= ExecManagerPREPARED;
}

//------------------------------------------------------------------------------
UInt8  CheckExecManager(TExecManagerStruct* ExecManager)
{
    if (!ExecManager)
    {
        return(false);
    }
    if (ExecManager->execControl != ExecManagerSELFCONTROL)
    {
        return(false);
    }
    return ((ExecManager->execStatus & ExecManagerCHECK) == ExecManagerREADY) ;
}

//------------------------------------------------------------------------------
void ExecuteExecManager(TExecManagerStruct* ExecManager)
{
    if (!ExecManager)
    {
        return;
    }
    if (ExecManager->execControl != ExecManagerSELFCONTROL)
    {
        return;
    }
    if ((ExecManager->execStatus & ExecManagerCHECK) == ExecManagerREADY)
    {
        ExecManager->execStatus |= ExecManagerEXECUTING;
    }
    ExecManager->execStatus &= (~ExecManagerSTOPED);
}

//------------------------------------------------------------------------------
void FinishExecManager(TExecManagerStruct * ExecManager)
{
    if (!ExecManager )
    {
        return;
    }
    if (ExecManager->execControl != ExecManagerSELFCONTROL)
    {
        return;
    }
    if ( ExecManager->execStatus&ExecManagerEXECUTING )
    {
        ExecManager->execStatus |= ExecManagerFINISHED;
    }
    ExecManager->execStatus &= (~ExecManagerEXECUTING);
}

//------------------------------------------------------------------------------
void StopExecManager(TExecManagerStruct * ExecManager)
{
    if (!ExecManager )
    {
        return;
    }
    if (ExecManager->execControl != ExecManagerSELFCONTROL)
    {
        return;
    }
    if ( ExecManager->execStatus&ExecManagerEXECUTING )
    {
        ExecManager->execStatus |= ExecManagerSTOPED;
    }
    ExecManager->execStatus &= (~ExecManagerEXECUTING);
}

//------------------------------------------------------------------------------
void FailExecManager(TExecManagerStruct * ExecManager)
{
    if (!ExecManager )
    {
        return;
    }
    if (ExecManager->execControl != ExecManagerSELFCONTROL)
    {
        return;
    }
    ExecManager->execStatus |= ExecManagerFAIL;
}

//------------------------------------------------------------------------------
void * DestroyExecManager(void* objectPtr, TExecManagerStruct * ExecManager)
{
    if ( !ExecManager )
    {
        return(NULL);
    }
    if (ExecManager->execControl != ExecManagerSELFCONTROL)
    {
        return(NULL);
    }

    ExecManager->execControl = 0;
    ExecManager->execStatus &= (~ExecManagerCHECK);

    if ( ((ExecManager->execStatus&ExecManagerDIMMEMORY ) == ExecManagerDIMMEMORY) && ExecManager->objectPtr)
    {
        setmem(ExecManager->objectPtr, ExecManager->objectSize,0);
        ExecManager->objectSize = 0;
        ExecManager->execStatus = 0;
        FREE_MEMORY(ExecManager->objectPtr);
        ExecManager->objectPtr = NULL;
        return(NULL);
    }
    return((void*) objectPtr);
}

