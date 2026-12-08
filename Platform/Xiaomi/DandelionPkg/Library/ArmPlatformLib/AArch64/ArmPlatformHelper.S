//
//  Copyright (c) 2012-2013, ARM Limited. All rights reserved.
//  Copyright (c) 2026, Dandelion UEFI Project.
//
//  SPDX-License-Identifier: BSD-2-Clause-Patent
//

#include <AsmMacroLib.h>
#include <Library/ArmLib.h>

//
// Called by ArmPlatformPkg-style PrePi implementations before the stack is
// available.  The Dandelion PrePi does not call it, but the symbol must exist
// for the ArmPlatformLib class contract.
//
ASM_FUNC(ArmPlatformPeiBootAction)
  ret
