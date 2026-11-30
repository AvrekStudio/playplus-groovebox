/* guest/lxr02/lxr02.ld : édition de liens de l'invité LXR-02 (firmware Erica Synths + notre carte) dans la grande zone
 * SDRAM des invités (8 Mo, PGI_SDRAM8_BASE, cfw/src/pgi.h), sur le modèle de guest/sdk/sdram8.ld.
 * Le firmware place du code en ITCM (.itcm_text) et des variables en DTCM (.dtcm initialisées, .dtcmz à zéro) : ici
 * tout va en SDRAM avec le reste. main() recopie l'ITCM (memcpy de _itcm_data vers _itcm_text_start, longueur
 * _itcm_text_end - _itcm_text_start) : les deux bornes sont égales, la copie est vide. */
MEMORY { SDRAM (rwx) : ORIGIN = 0x81800000, LENGTH = 0x7FE000 }
SECTIONS
{
    .text : {
        KEEP(*(.pgi_header))
        *(.text .text.*)
        *(.itcm_text .itcm_text.*)
        *(.rodata .rodata.*)
        . = ALIGN(4);
        _itcm_text_start = .;
        _itcm_text_end = .;
        _itcm_data = .;
    } > SDRAM
    .data : ALIGN(8) {
        *(.data .data.*)
        *(.dtcm .dtcm.*)
    } > SDRAM
    . = ALIGN(8);
    __pgi_image_end = .;
    .bss (NOLOAD) : ALIGN(8) {
        *(.bss .bss.* COMMON)
        *(.dtcmz .dtcmz.*)
        . = ALIGN(32);
        *(.lxrcard)          /* (30/11) la carte de 6 Mo tout en haut : pile du firmware, tas, FX_BUFFER en dessous,
                                aux mêmes adresses qu'avec une carte de 2 Mo (la seule disposition vue marcher) */
    } > SDRAM
    . = ALIGN(8);
    __pgi_bss_end = .;
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.ARM.attributes) *(.init_array*) *(.fini_array*)
                  *(.preinit_array*) *(._user_heap*) *(.isr_vector*) }
}
