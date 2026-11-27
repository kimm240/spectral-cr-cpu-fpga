"""Cross-compile only; no FPGA project, live board, deployment or bitstream."""
import hashlib,json,re,subprocess
from pathlib import Path
h=Path(__file__).resolve().parent;root=h.parents[1];out=root/'build/continuum_removal/hls_dse/apm/q20_matched_first_fpga_build'
if out.exists():raise FileExistsError(out)
out.mkdir(parents=True)
names=('arm_smp_cached_start.S','matched_first/fpga.c','cr_q20_slot_queue4.c','cr_q20_mask55_bitmap_neon_candidate.c','cr_q20_pack55.c','cr_q20_compact55_dma_plan.c','cr_q20_compact55_transaction.c','cr_q20_vector55_split.c','cr_q20_a9_compact_cfg_mapped.c','cr_q20_a9_compact_noncache.c','cr_q20_packed_decode_coalesce.c')
headers=('arm_q20_mask55_vector55_async_queue4.c','cr_q20_mask55_fused_compact_direct.h','arm_q20_mask55_compact55_async_queue4_copy5_8.c','arm_q20_mask55_vector55_async_queue4_copy5_8.c','cr_q20_vector55_split.h','arm_smp_cached.ld','cr_q20_slot_queue4.h','cr_q20_mask55.h','cr_q20_mask55_fused_compact.h','cr_q20_pack55.h','cr_q20_compact55_dma_plan.h','cr_q20_compact55_transaction.h','cr_q20_compact_transaction.h','cr_q20_compact55_split.h','cr_q20_a9_noncache.h','cr_q20_a9_compact_cfg.h','cr_q20_packed_decode.h','cr_q20_fast_event_cross55.h','cr_q20_fast_event55.h','cr_q20_init_metadata.h','cr_q20_scatter_decoded55.h','cr_q20_dma_plan.h','cr_q20_dma_transaction.h')
files=[h/n for n in names+headers]+[Path(__file__)];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest();before={str(p):sha(p) for p in files}
tool=Path('/tools/Xilinx/2025.1/gnu/aarch32/lin/gcc-arm-none-eabi/bin');elf=out/'candidate.elf'
flags=['-marm','-mcpu=cortex-a9','-mfpu=neon','-mfloat-abi=hard','-std=c11','-O2','-flto','-Wall','-Wextra','-Werror','-ffreestanding','-nostdlib',f'-I{h}','-DCR_L2','-DCR_OUTPUT_NONCACHE','-DCR_EXTRA_OUTPUT_SECTION','-DCR_INTEGER_INPUT_NONCACHE',f'-Wl,-T,{h/"arm_smp_cached.ld"}']
subprocess.run([str(tool/'arm-none-eabi-gcc'),*flags,*[str(h/n) for n in names],'-Wl,--start-group','-lc','-lgcc','-lnosys','-Wl,--end-group','-o',str(elf)],check=True)
syms=subprocess.check_output([str(tool/'arm-none-eabi-nm'),'-n',str(elf)],text=True);(out/'symbols.txt').write_text(syms)
for name,addr in (('_start',0x04000040),('g_pipe_result',0x12000)):
 m=re.search(r'^([0-9a-f]+)\s+\w\s+'+name+r'$',syms,re.M)
 if not m or int(m[1],16)!=addr:raise ValueError('symbol layout mismatch '+name)
assert before=={str(p):sha(p) for p in files}
report={'status':'cross_compiled_not_board_tested','scope':'A9 vector55 ELF assumes single control interface 0x40000000 and DMA 0x40400000. Abort unavailable; XSA, reset, cache coherency and bitstream compatibility require independent validation. No project generated, routing, board test or deployment.','flags':flags,'source_sha256':before,'elf_sha256':sha(elf)}
(out/'results.json').write_text(json.dumps(report,indent=2)+'\n');print('VECTOR55_NEON_ELF_BUILT_NOT_RUN')
