/* la banque de samples d'usine de LOOM-8 (tools/loom_samples.py build OUT.bin factory : les 12 samples des kits et
 * instruments, en-tête « LSMP »), copiée dans les fenêtres simulées si /Guests/LOOM-8/samples.bin manque */
    .section .rodata.loom_bank, "a"
    .balign 4
    .global loom_bank
    .global loom_bank_end
loom_bank:
    .incbin LOOM_BANK_BIN
loom_bank_end:
