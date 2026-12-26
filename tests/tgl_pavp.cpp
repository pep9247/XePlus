#include "kern_tgl_pavp.hpp"
#include <assert.h>
#include <stdio.h>
int main() {
	using namespace TGLPAVP;
	// AppleIntelTGLGraphics 16.0.32 PAVPCommandCallback+0x170 (file 0x29dc0):
	// mov rax, [r15+0x1278]; mov rax, [rax+0xb8]
	const uint8_t fault[] {0x49,0x8B,0x87,0x78,0x12,0x00,0x00,0x48,0x8B,0x80,0xB8,0x00,0x00,0x00};
	assert(sessionOffset(fault, sizeof(fault)) == 0x1278);
	uint8_t padded[Scan] {};
	for (unsigned i = 0; i < sizeof(fault); ++i) padded[0x40 + i] = fault[i];
	assert(sessionOffset(padded, sizeof(padded)) == 0x1278);
	assert(sessionOffset(fault, 13) == 0);
	assert(sessionOffset(nullptr, sizeof(fault)) == 0);
	// The earlier MMIO load (this+0x1240) must not qualify: its next instruction
	// is not the NULL+0xb8 dereference.
	const uint8_t mmio[] {0x49,0x8B,0x87,0x40,0x12,0x00,0x00,0x8B,0x80,0xC0,0x82,0x10,0x00,0xB9};
	assert(sessionOffset(mmio, sizeof(mmio)) == 0);
	uint8_t unaligned[14];
	for (unsigned i = 0; i < 14; ++i) unaligned[i] = fault[i];
	unaligned[3] = 0x79; // 0x1279
	assert(sessionOffset(unaligned, sizeof(unaligned)) == 0);
	uint8_t twice[28];
	for (unsigned i = 0; i < 14; ++i) { twice[i] = fault[i]; twice[14 + i] = fault[i]; }
	assert(sessionOffset(twice, sizeof(twice)) == 0); // ambiguous donor
	int live = 1;
	assert(missing(nullptr));
	assert(!missing(&live));
	assert(NoDevice == 0xe00002c0);
	puts("tgl_pavp: PASS");
}
