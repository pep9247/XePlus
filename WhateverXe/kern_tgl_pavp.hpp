// Guard for IntelAccelerator::PAVPCommandCallback NULL+0xb8 (#15).
//
// AppleIntelTGLGraphics 16.0.32 startGraphicsEngine calls
// PAVPCommandCallback(command 3) on the path where accelerator+0x1268 is
// live but bit 3 of accelerator+0x1300 is clear, so the PAVP session object
// is never stored at accelerator+session. The callback still does
//   mov rax, [r15+session]
//   mov rax, [rax+0xb8]
// and panics with CR2=0xb8 when that session is NULL (MSI GF63 11UC, 9A68,
// Big Sur 11.7.11). The same function returns kIOReturnNoDevice (0xe00002c0)
// when PAVP is off, and startGraphicsEngine ignores the result.
//
// sessionOffset() accepts only that exact instruction pair, so a donor whose
// compiler used a different register or displacement is left alone. A real
// session pointer is passed through.
#ifndef kern_tgl_pavp_hpp
#define kern_tgl_pavp_hpp

#include <stddef.h>
#include <stdint.h>

namespace TGLPAVP {

constexpr uint32_t NoDevice = 0xe00002c0; // kIOReturnNoDevice
constexpr size_t Scan = 0x180; // fault site is PAVPCommandCallback+0x170

// Displacement of `mov rax, [r15+disp32]; mov rax, [rax+0xb8]`, or 0.
inline uint32_t sessionOffset(const uint8_t *code, size_t size) {
	if (!code) return 0;
	const size_t n = size < Scan ? size : Scan;
	if (n < 14) return 0;
	uint32_t found = 0;
	unsigned hits = 0;
	for (size_t i = 0; i + 14 <= n; ++i) {
		if (code[i] != 0x49 || code[i + 1] != 0x8B || code[i + 2] != 0x87) continue;
		if (code[i + 7] != 0x48 || code[i + 8] != 0x8B || code[i + 9] != 0x80) continue;
		if (code[i + 10] != 0xB8 || code[i + 11] || code[i + 12] || code[i + 13]) continue;
		const uint32_t off = uint32_t(code[i + 3]) | (uint32_t(code[i + 4]) << 8) |
			(uint32_t(code[i + 5]) << 16) | (uint32_t(code[i + 6]) << 24);
		if (off < 0x1000 || off > 0x2000 || (off & 7)) continue;
		found = off;
		++hits;
	}
	return hits == 1 ? found : 0;
}

inline bool missing(const void *session) { return session == nullptr; }

} // namespace TGLPAVP
#endif
