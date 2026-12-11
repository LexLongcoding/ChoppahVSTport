/* SPDX-License-Identifier: MPL-2.0 */
/* The engine copies' tables and who holds which (one plugin instance a copy). */
#include "chp_api.hpp"
#include <mutex>

#define CHP_CAT2(a, b) a##_c##b
#define CHP_CAT(a, b) CHP_CAT2(a, b)
#define CHP_DECL(k) extern const chp_api CHP_CAT(chp_api_tab, k);
#define CHP_REF(k) &CHP_CAT(chp_api_tab, k),
#define CHP_EACH16(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)

#if CHP_COPIES != 16
#error "chp_api_table.cpp lists 16 copies: change CHP_EACH16 with CHP_COPIES"
#endif

CHP_EACH16(CHP_DECL)
static const chp_api *const TABLE[CHP_COPIES] = {CHP_EACH16(CHP_REF)};
static std::mutex lock_;
static bool taken[CHP_COPIES];

int chp_engine_acquire()
{
    std::lock_guard<std::mutex> g(lock_);
    for (int k = 0; k < CHP_COPIES; k++)
        if (!taken[k]) {
            taken[k] = true;
            return k;
        }
    return -1;
}

void chp_engine_release(int k)
{
    std::lock_guard<std::mutex> g(lock_);
    if (k >= 0 && k < CHP_COPIES)
        taken[k] = false;
}

const chp_api *chp_engine_api(int k) { return k >= 0 && k < CHP_COPIES ? TABLE[k] : nullptr; }
