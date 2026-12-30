/* While CarPlay owns the audio source, show CarPlay in the status bar.
 * Leave the native Entertainment details pane untouched. */
#ifndef CPL_META_HMI_H
#define CPL_META_HMI_H


struct CplMetaHmiHost {
    const char* profile;                   /* name of the HmiMain profile in use, 0 = none matched */
    unsigned long (*xlat)(unsigned long);  /* an address of the base build (iba_profiles.h) -> this build */
    void* hmi_pu;                          /* the HMI ProcUnit (the plugin's) and its executor's offset */
    unsigned hmi_exec_off;
    int (*log)(const char*);
    int (*spawn)(void* (*)(void*));        /* starts a detached thread, 0 = ok */
    void (*sleep_ms)(unsigned);
    int (*audio_ours)(void);               /* 1 while CarPlay holds its sound connection (0x80) */
};

/* Called once on the HMI thread after the plugin found its HmiMain profile and ProcUnit. Copies *host. */
void cpl_meta_hmi_start(const CplMetaHmiHost* host);
/* Plugin destroyed (HMI thread): what was written is put back, the poll thread ends. */
void cpl_meta_hmi_stop(void);

/* Pure helper, exposed for the host tests. */
/* UTF-8 -> UTF-16 (code points above U+FFFF and malformed bytes become '?'); at most cap - 1 units, NUL-terminated.
 * Returns the number of units. */
unsigned cpl_meta_utf16(const char* utf8, unsigned short* out, unsigned cap);

#endif
