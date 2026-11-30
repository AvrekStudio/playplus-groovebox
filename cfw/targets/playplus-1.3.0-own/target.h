/* Cible « base » : le firmware officiel 1.3.0 + le réglage Knob Touch seulement (knob_touch.c).
 * Firmware minimal pour apprendre la machine (choix du propriétaire, 25/11/2026). */
#ifndef TARGET_H
#define TARGET_H

#define TARGET_NAME "Play+ 1.3.0 Avrek OS"
/* (0.8.0) la région ext (target.json « ext », ext.c) : adresse, signature « CFWX », taille au plus */
#define CFW_EXT_BASE 0x60190B00u
#define CFW_EXT_MAGIC 0x58574643u
#define CFW_EXT_MAX 0x10000u
#define CFW_VERSION_STRING "1.3.0-AVREK-OS0.8.0"

#endif
