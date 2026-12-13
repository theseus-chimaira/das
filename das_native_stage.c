/* Compile one of the independently linked native stage modules.
 * The experimental overlay bundle is not installed by default. */
#define DAS_NATIVE 1
#ifndef DAS_NATIVE_STAGE
#error select DAS_NATIVE_STAGE (0=resident, 1=layout, 2=prepare, 3=emit, 4=finish, 5=cold, 6=setup)
#endif
#if DAS_NATIVE_STAGE < 0 || DAS_NATIVE_STAGE > 6
#error invalid native stage
#endif
#include "das.c"
