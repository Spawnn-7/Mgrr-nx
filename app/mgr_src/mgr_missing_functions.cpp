// Guest functions the code generator did not find, written by hand and registered at startup.
// Folded into app/overrides.toml once before the final -O3 + PGO + LTO release build.

#include "../generated/default/sa2_pch.h"

#include <bit>
#include <rex/system/function_dispatcher.h>

#include "mgr_missing_functions.h"

// Sundowner fight forwarding thunks (TU4: 0x8245E858 / 0x8245E870):
DEFINE_REX_FUNC(sub_8245E858) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = REX_LOAD_D_U32(ctx.r4.u32, 0);
  ctx.r4.u64 = ctx.r5.u64;
  ctx.r11.u64 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.r10.u64 = REX_LOAD_D_U32(ctx.r11.u32, 36);
  ctx.ctr.u64 = ctx.r10.u64;
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_8245E870) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = REX_LOAD_D_U32(ctx.r4.u32, 0);
  ctx.r6.u64 = ctx.r7.u64;
  ctx.r11.u64 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.r10.u64 = REX_LOAD_D_U32(ctx.r11.u32, 40);
  ctx.ctr.u64 = ctx.r10.u64;
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

// Post-logo crash (mgr_037.log) + 13 unmatched TU4 gap functions:
DEFINE_REX_FUNC(sub_828D6FC0) {
  REX_FUNC_PROLOGUE();
  const u32 r11_0 = REX_LOAD_D_U32(ctx.r3.u32, 4);
  ctx.f1.f64 = double(std::bit_cast<float>(u32(REX_LOAD_D_U32(ctx.r3.u32, 8))));
  const u32 r9_0 = 0x838D0000u + 0x1558u;
  const u32 r10_0 = uint32_t(int32_t(r11_0) >> 8) & 0xFFFFu;
  const u32 r8_0 = REX_LOAD_D_U32(r9_0, 112);
  if (!(r10_0 < r8_0)) {
    return;
  }
  const u32 r9_1 = REX_LOAD_D_U32(r9_0, 128);
  const u32 r10_1 = ((r10_0 << 3) & 0xFFFFFFF8u) + r9_1;
  const u32 r9_2 = REX_LOAD_D_U32(r10_1, 0);
  const u32 r8_1 = r9_2 ^ r11_0;
  const u32 r7_0 = r8_1 & 0xFFFFFF00u;
  if (r7_0 != 0) {
    return;
  }
  const u32 r11_1 = REX_LOAD_D_U32(r10_1, 4);
  if (r11_1 == 0) {
    return;
  }
  ctx.r3.u64 = REX_LOAD_D_U32(r11_1, 4);
  REX_CALL_INDIRECT_FUNC(0x82570CC8u);
}

DEFINE_REX_FUNC(sub_822A78A0) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = 0x838CCE34u;
}

DEFINE_REX_FUNC(sub_822A9240) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = 0x838C1448u;
}

DEFINE_REX_FUNC(sub_82698260) {
  REX_FUNC_PROLOGUE();
  const u32 f0_bits = REX_LOAD_D_U32(0x820F0000u, 29472);
  const u32 f13_bits = REX_LOAD_D_U32(0x820D0000u, 6724);
  ctx.f0.f64 = double(std::bit_cast<float>(f0_bits));
  ctx.f13.f64 = double(std::bit_cast<float>(f13_bits));
  REX_STORE_D_U32(ctx.r3.u32, 16, f0_bits);
  REX_STORE_D_U32(ctx.r3.u32, 20, f0_bits);
  REX_STORE_D_U32(ctx.r3.u32, 24, f13_bits);
  REX_STORE_D_U32(ctx.r3.u32, 28, f13_bits);
  REX_STORE_D_U32(ctx.r3.u32, 32, f0_bits);
  REX_STORE_D_U32(ctx.r3.u32, 36, f0_bits);
  REX_CALL_INDIRECT_FUNC(0x82697E60u);
}

DEFINE_REX_FUNC(sub_8292BF30) {
  REX_FUNC_PROLOGUE();
  ctx.r4.u64 = 0xFFFFu;
  ctx.r3.u64 = REX_LOAD_D_U32(0x83AD0000u, -14948);
  const u32 r10 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.ctr.u64 = REX_LOAD_D_U32(r10, 92);
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_82931D20) {
  REX_FUNC_PROLOGUE();
  const u32 r11_0 = REX_LOAD_D_U32(0x838CFC40u, 8);
  const u32 r9_0 = REX_LOAD_D_U32(r11_0, 4);
  if ((r9_0 & 2u) == 0) {
    return;
  }
  const u32 r11_1 = REX_LOAD_D_U32(0x83C70000u, -10448);
  if ((r11_1 & 0xFu) == 0) {
    return;
  }
  const u32 r11_2 = REX_LOAD_D_U32(0x83A68950u, 21396);
  if (r11_2 == 0) {
    return;
  }
  ctx.r3.s64 = 62;
  REX_CALL_INDIRECT_FUNC(0x829F6D18u);
}

DEFINE_REX_FUNC(sub_82932EC0) {
  REX_FUNC_PROLOGUE();
  ctx.r3.s64 = 39;
  REX_CALL_INDIRECT_FUNC(0x829F6D18u);
}

DEFINE_REX_FUNC(sub_82934210) {
  REX_FUNC_PROLOGUE();
  u32 r11 = REX_LOAD_D_U32(0x83A70040u, 52);
  r11 &= 0xFFFFFF9Fu;
  r11 &= 0xFFFFFBFFu;
  REX_STORE_D_U32(0x83A70040u, 52, r11);
  REX_CALL_INDIRECT_FUNC(0x82934080u);
}

DEFINE_REX_FUNC(sub_829415B0) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = REX_LOAD_D_U32(ctx.r3.u32, 284);
  if (ctx.r3.u32 == 0) {
    return;
  }
  REX_CALL_INDIRECT_FUNC(0x82D31668u);
}

DEFINE_REX_FUNC(sub_82A585F0) {
  REX_FUNC_PROLOGUE();
  const u32 r9 = REX_LOAD_D_U32(ctx.r3.u32, 15200);
  const u32 r11 = ctx.r3.u32;
  ctx.r3.u64 = r11 + 15200u;
  const u32 r8 = REX_LOAD_D_U32(r9, 12);
  REX_STORE_D_U8(r11, 15192, 2);
  ctx.ctr.u64 = r8;
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_82CEBF98) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = REX_LOAD_D_U32(0x83AD0000u, -15148);
  const u32 r10 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.ctr.u64 = REX_LOAD_D_U32(r10, 20);
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_82CEBFB0) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = REX_LOAD_D_U32(0x83AD0000u, -15148);
  const u32 r10 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.ctr.u64 = REX_LOAD_D_U32(r10, 16);
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_82CEBFC8) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = REX_LOAD_D_U32(0x83AD0000u, -15148);
  const u32 r10 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.ctr.u64 = REX_LOAD_D_U32(r10, 12);
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_82CF2090) {
  REX_FUNC_PROLOGUE();
  ctx.r3.u64 = REX_LOAD_D_U32(0x83AD0000u, -15152);
  const u32 r10 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.ctr.u64 = REX_LOAD_D_U32(r10, 12);
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

// Jetstream post-cutscene crash (mgr_038.log) + remaining 11 0x82/0x83 TU4 vtable gap functions:
DEFINE_REX_FUNC(sub_8292BAD0) {
  REX_FUNC_PROLOGUE();
  REX_CALL_INDIRECT_FUNC(0x8292B8F0u);
}

DEFINE_REX_FUNC(sub_8306E260) {
  REX_FUNC_PROLOGUE();
  const u32 r10 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.r4.s64 = 0;
  const u32 r11 = REX_LOAD_D_U32(ctx.r3.u32, 1200);
  const u32 r9 = r11 & ~1u;
  const u32 r8 = REX_LOAD_D_U32(r10, 200);
  REX_STORE_D_U32(ctx.r3.u32, 1200, r9);
  ctx.ctr.u64 = r8;
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_83072720) {
  REX_FUNC_PROLOGUE();
  const u32 r10 = REX_LOAD_D_U32(ctx.r3.u32, 0);
  ctx.r4.s64 = 1;
  const u32 r11 = REX_LOAD_D_U32(ctx.r3.u32, 1200);
  const u32 r9 = r11 | 1u;
  const u32 r8 = REX_LOAD_D_U32(r10, 200);
  REX_STORE_D_U32(ctx.r3.u32, 1200, r9);
  ctx.ctr.u64 = r8;
  REX_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

DEFINE_REX_FUNC(sub_83086008) {
  REX_FUNC_PROLOGUE();
}

DEFINE_REX_FUNC(sub_830C21A8) {
  REX_FUNC_PROLOGUE();
  ctx.r3.s64 = 0;
}

DEFINE_REX_FUNC(sub_830CE688) {
  REX_FUNC_PROLOGUE();
  REX_CALL_INDIRECT_FUNC(0x8307C710u);
}

DEFINE_REX_FUNC(sub_8311AB00) {
  REX_FUNC_PROLOGUE();
  u32 r11 = REX_LOAD_D_U32(ctx.r3.u32, 1400);
  r11 = REX_LOAD_D_U32(r11, 304);
  if (r11 == 0) {
    return;
  }
  const u32 r10 = REX_LOAD_D_U32(r11, 0);
  if (r10 == 0) {
    return;
  }
  r11 = REX_LOAD_D_U32(r11, 4);
  REX_STORE_D_U32(ctx.r3.u32, 1168, r11);
}

namespace mgr {

void RegisterMissingFunctions(rex::runtime::FunctionDispatcher* dispatcher) {
  static const struct {
    uint32_t guest;
    PPCFunc* host;
  } kFunctions[] = {
      {0x8245E858, sub_8245E858},
      {0x8245E870, sub_8245E870},
      {0x828D6FC0, sub_828D6FC0},
      {0x822A78A0, sub_822A78A0},
      {0x822A9240, sub_822A9240},
      {0x82698260, sub_82698260},
      {0x8292BF30, sub_8292BF30},
      {0x82931D20, sub_82931D20},
      {0x82932EC0, sub_82932EC0},
      {0x82934210, sub_82934210},
      {0x829415B0, sub_829415B0},
      {0x82A585F0, sub_82A585F0},
      {0x82CEBF98, sub_82CEBF98},
      {0x82CEBFB0, sub_82CEBFB0},
      {0x82CEBFC8, sub_82CEBFC8},
      {0x82CF2090, sub_82CF2090},
      {0x8292BAD0, sub_8292BAD0},
      {0x8306E260, sub_8306E260},
      {0x83072700, sub_8306E260},
      {0x83072720, sub_83072720},
      {0x83072740, sub_8306E260},
      {0x83072850, sub_8306E260},
      {0x83072928, sub_8306E260},
      {0x83086008, sub_83086008},
      {0x8308CCB0, sub_83086008},
      {0x830C21A8, sub_830C21A8},
      {0x830CE688, sub_830CE688},
      {0x8311AB00, sub_8311AB00},
  };
  int registered = 0;
  for (const auto& f : kFunctions) {
    if (dispatcher->GetFunction(f.guest)) {
      continue;  // a later codegen run found it: keep the generated one
    }
    if (dispatcher->SetFunction(f.guest, f.host)) {
      ++registered;
    }
  }
  REXLOG_INFO("[mgr] {} hand-written guest functions registered (mgr_missing_functions.cpp)", registered);
}

}  // namespace mgr
