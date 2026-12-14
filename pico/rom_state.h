#ifndef ROM_STATE_H_
#define ROM_STATE_H_

#define ROM_STATE_FLAGS 0
#define ROM_STATE_NMI_ACTIVE 4
#define ROM_STATE_WRITEABLE_ADDRESS 8
#define ROM_STATE_FLAGS_ON_NMI_EXIT 12
#define ROM_STATE_LAST_FE_WRITE 16
#define ROM_STATE_LAST_7FFD_WRITE 17
#define ROM_STATE_LAST_1FFD_WRITE 18


#ifndef __ASSEMBLER__

struct RomState {
    // bit 0 is set if we are serving a rom from the pico
    // bit 1 is set if we should serve the nmi rom when we execute an instruction at 0x66
    uint32_t flags;
    // non-zero if the nmi rom is active.
    uint32_t nmi_active;
    // The address in ROM that writes are enabled from. If a ROM is active then
    // we allow writes from this address onwards. For writable ROMs we prevent
    // write below address 16 because the normal Spectrum rom does write to
    // these lower locations in a number of places and relies on this having
    // no effect. Setting this value above 16KB effectively disables writes and
    // means we are serving a non-writable ROM
    uint32_t writableStartAddress;
    // Records whether a ROM was being served by the Pico when the nmi was
    // activated. This allows us to return correctly when we exit the nmi routine
    // and either restore or the internal ROM or continue serving up our custom
    // ROM
    uint32_t flags_on_nmi_exit;

    // The last write to port 0x1FE, the lower 3 bits hold the border colour.
    uint8_t last_FE_write;
    uint8_t last_7FFD_write;
    uint8_t last_1FFD_write;
};

static_assert(__offsetof(RomState, flags) == ROM_STATE_FLAGS );
static_assert(__offsetof(RomState, nmi_active) == ROM_STATE_NMI_ACTIVE );
static_assert(__offsetof(RomState, writableStartAddress) == ROM_STATE_WRITEABLE_ADDRESS );
static_assert(__offsetof(RomState, flags_on_nmi_exit) == ROM_STATE_FLAGS_ON_NMI_EXIT );
static_assert(__offsetof(RomState, last_FE_write) == ROM_STATE_LAST_FE_WRITE );
static_assert(__offsetof(RomState, last_7FFD_write) == ROM_STATE_LAST_7FFD_WRITE );
static_assert(__offsetof(RomState, last_1FFD_write) == ROM_STATE_LAST_1FFD_WRITE );

#endif

#endif