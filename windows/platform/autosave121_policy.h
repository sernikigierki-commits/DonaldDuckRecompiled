#ifndef DPC_AUTOSAVE121_POLICY_H
#define DPC_AUTOSAVE121_POLICY_H
/* STEP 121H/121I policy shared by the game hook, the native menu draw hook
 * and the Windows host-side tests. Keep this file free of guest memory. */
#include <stdint.h>

#define AUTOSAVE121_NOTICE_MS 2800u
#define AUTOSAVE121_FADE_MS 500u
#define AUTOSAVE121_FADE_START (AUTOSAVE121_NOTICE_MS - AUTOSAVE121_FADE_MS)
#define AUTOSAVE121_MAX_EVENT_AGE_MS 120000ull

/* Never invent a slot. 0 means "no native slot selected". */
static inline uint32_t autosave121_normalize_slot(uint32_t slot, uint32_t max_slot) {
    return (slot >= 1u && slot <= max_slot) ? slot : 0u;
}

/* 0 = hidden; otherwise the alpha for the current frame. The visibility
 * window starts on the first rendered frame, never when the save completed. */
static inline unsigned autosave121_notice_alpha(unsigned long long age_ms) {
    if (age_ms >= AUTOSAVE121_NOTICE_MS) return 0u;
    if (age_ms <= AUTOSAVE121_FADE_START) return 255u;
    return (unsigned)((AUTOSAVE121_NOTICE_MS - age_ms) * 255u / AUTOSAVE121_FADE_MS);
}

static inline int autosave121_notice_eligible(int state,
                                              unsigned long long event_ms,
                                              unsigned long long now_ms,
                                              unsigned long long first_draw_ms,
                                              int on_map) {
    if (!(state == 2 || state == 3)) return 0;
    if (!event_ms || now_ms < event_ms) return 0;
    if (now_ms - event_ms >= AUTOSAVE121_MAX_EVENT_AGE_MS) return 0;
    if (!on_map) return 0;
    /* Loading the world map may take far longer than the notice duration.
     * Do not start (or expire) the timer until the first visible draw. */
    if (first_draw_ms) {
        if (now_ms < first_draw_ms) return 0;
        if (now_ms - first_draw_ms >= AUTOSAVE121_NOTICE_MS) return 0;
    }
    return 1;
}

/* 14 supported languages, index order is the original game's language slot.
 * [0]=setting name, [1]=on, [2]=off, [3]=saving, [4]=saved, [5]=failed. */
static const char *const autosave121_labels[14][6]={
{"AUTOZAPIS","WL.","WYL.","ZAPISYWANIE","ZAPISANO","BLAD ZAPISU"},
{"SAUVEGARDE AUTO","OUI","NON","SAUVEGARDE","SAUVEGARDE OK","ERREUR DE SAUVEGARDE"},
{"AUTOGUARDADO","SI","NO","GUARDANDO","GUARDADO","ERROR AL GUARDAR"},
{"SALVATAGGIO AUTO","SI","NO","SALVATAGGIO","SALVATO","ERRORE SALVATAGGIO"},
{"AUTOSPEICHERN","AN","AUS","SPEICHERN","GESPEICHERT","SPEICHERFEHLER"},
{"AUTOSPARA","PA","AV","SPARAR","SPARAT","SPARFEL"},
{"AUTOGEM","TIL","FRA","GEMMER","GEMT","GEMMEFEJL"},
{"AUTOLAGRING","PA","AV","LAGRER","LAGRET","LAGRINGSFEIL"},
{"AUTOTALLENNUS","ON","OFF","TALLENTAA","TALLENNETTU","TALLENNUSVIRHE"},
{"AUTOM. OPSLAAN","AAN","UIT","OPSLAAN","OPGESLAGEN","OPSLAGFOUT"},
{"AUTOSAVE","ON","OFF","AUTOSAVING","SAVED","SAVE FAILED"},
{"SALVAR AUTO","SIM","NAO","SALVANDO","SALVO","ERRO AO SALVAR"},
{"ABTOCOXPAHEH\345E","BK\347","B\362K\347","COXPAHEH\345E","COXPAHEHO","O\356\345\340KA 3A\350\345C\345"},
{"AUTO ULOZENI","ANO","NE","UKLADANI","ULOZENO","CHYBA ULOZENI"}
};

#endif
