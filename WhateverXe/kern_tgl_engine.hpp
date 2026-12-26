// Guard for the startGraphicsEngine use of accelerator+0x1258 (#15).
//
// On 16.0.32 the PAVP call returns to startGraphicsEngine+0xC12. The next
// known site is the IGHardwareContext factory at +0xC8E, which loads
// accelerator+0x150, not +0x1258. The bytes in between are not in this tree.
// find() therefore accepts only one shape, and only one of them:
//
//   mov rdi, [r13|r15+0x1258]; call rel32
//   mov rdi, [r13|r15+0x1258]; mov rax, [rdi]; call [rax+disp32]
//
// disp32 must be an 8-aligned vtable slot below 0x800. A second copy, a
// store, the +0x150 factory, the PAVP NULL+0xb8 pair, or a load that already
// tests rdi and branches are not the call. Those stay Kind::None so the
// donor is left alone. A non-NULL rdi is passed through by the route.
#ifndef kern_tgl_engine_hpp
#define kern_tgl_engine_hpp

#include <stddef.h>
#include <stdint.h>

namespace TGLEngine {

constexpr uint32_t Field = 0x1258;
constexpr uint32_t Window = 0xC12; // first byte after the PAVP call returns
constexpr uint32_t WindowEnd = 0xC90; // exclusive; the +0x150 factory is at +0xC8E

enum class Kind : uint32_t { None, Direct, Virtual };

struct Call {
	Kind kind;
	uint32_t at; // mov offset within the scanned bytes
	uint32_t length; // 12 direct, 16 virtual
	uint32_t callAt; // E8 or FF 90, within the scanned bytes
	int32_t rel; // direct rel32; 0 for a vtable call
	uint8_t base; // 13 or 15
	uint32_t vt; // virtual displacement; 0 for a direct call
};

inline int32_t read32(const uint8_t *p) {
	return int32_t(uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
		(uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24));
}

// Exactly one recognized call, or a zero Call (kind None).
inline Call find(const uint8_t *code, size_t size) {
	Call none {};
	if (!code || size < 12) return none;
	Call found {};
	unsigned hits = 0;
	for (size_t i = 0; i + 12 <= size; ++i) {
		if (code[i] != 0x49 || code[i + 1] != 0x8B) continue;
		const uint8_t modrm = code[i + 2];
		if (modrm != 0xBD && modrm != 0xBF) continue; // rdi, [r13|r15+disp32]
		if (uint32_t(read32(code + i + 3)) != Field) continue;
		// `test rdi, rdi; jz` means this donor already handles NULL.
		if (i + 11 <= size && code[i + 7] == 0x48 && code[i + 8] == 0x85 &&
			code[i + 9] == 0xFF && code[i + 10] == 0x74)
			continue;
		const uint8_t base = modrm == 0xBD ? 13 : 15;
		uint32_t length = 0;
		Call call {};
		call.base = base;
		call.at = static_cast<uint32_t>(i);
		if (code[i + 7] == 0xE8) {
			length = 12;
			call.kind = Kind::Direct;
			call.length = length;
			call.callAt = static_cast<uint32_t>(i + 7);
			call.rel = read32(code + i + 8);
		} else if (i + 16 <= size && code[i + 7] == 0x48 && code[i + 8] == 0x8B &&
			code[i + 9] == 0x07 && code[i + 10] == 0xFF && code[i + 11] == 0x90) {
			const uint32_t vt = uint32_t(read32(code + i + 12));
			if (vt >= 0x800 || (vt & 7)) continue;
			length = 16;
			call.kind = Kind::Virtual;
			call.length = length;
			call.callAt = static_cast<uint32_t>(i + 10);
			call.vt = vt;
		} else continue;
		if (!hits) found = call;
		++hits;
		i += length - 1;
	}
	return hits == 1 ? found : none;
}

} // namespace TGLEngine
#endif
