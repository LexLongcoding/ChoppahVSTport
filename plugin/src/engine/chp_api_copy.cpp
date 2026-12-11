/* SPDX-License-Identifier: MPL-2.0 */
/* One engine copy's table (compiled CHP_COPIES times with CHP_COPY = 0..CHP_COPIES-1, chp_rename.h forced first: the
 * names below are then copy CHP_COPY's). The members' own names (p_*) are pasted, so they are not renamed. */
#include "chp_rename.h"
#include "chp_api.hpp"

#define CHP_API_VALUE(f) &::f,
extern const chp_api CHP_CAT(chp_api_tab, CHP_COPY);
const chp_api CHP_CAT(chp_api_tab, CHP_COPY) = {
    CHP_API_FUNCS(CHP_API_VALUE)
    BRK_FXT_NAME, BRK_SLX_NAME, BRK_KEY_MODE_NAME, BRK_ROLL_DIV_NAME, BRK_KEY_SLICES, BRK_KEY_ORDER,
};
