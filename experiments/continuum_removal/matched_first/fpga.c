#include "cr_q20_mask55_fused_compact.h"
#include "cr_q20_mask55_fused_compact_direct.h"
#define cr_q20_mask55_fused_compact cr_q20_mask55_fused_compact_direct
#include "cr_q20_vector55_split.h"
#define cr_q20_compact55_split cr_q20_vector55_split
#define cr_q20_compact55_start cr_q20_vector55_start
#define cr_q20_compact55_finish cr_q20_vector55_finish
#include "fpga_base.c"
