/* The picture modes: all that each of them is, and the only place with these numbers. cpl_plan.h says how one gets into
 * force for a session.
 *
 * The on-disk names remain compatible with existing picture.txt settings.
 * HD Mode (sharp) keeps the native 1280x480 picture and maxfps.txt.
 * Performance Mode (balanced) stretches 800x320 and offers up to 30 fps.
 *
 * fps: the highest rate offered to the iPhone, in steps of 5 (ap_info.c); 0: CPL_FPS_TXT, else CPL_FPS. Up to 30 each stretched
 *   picture stays for two of the panel's 59.3 refreshes (rgb_route.c quad_pace); 30 is the only even rate between 20 and 60.
 * stretch: to the full screen (l1_quad.h).
 * tvofree: the DSP does not wait for BMW's own video output, which takes 25 pictures a second and no more. Needed above 25,
 *   without use below. Only on DSP image 2363004, the one it was driven on: on the others the DSP waits as it always did, and
 *   Performance Mode offers 25 (cpl_plan.c). */
#ifndef CPL_PICTURE_H
#define CPL_PICTURE_H

enum { CPL_PIC_SHARP, CPL_PIC_BALANCED, CPL_PICS, CPL_PIC_DEFAULT = CPL_PIC_SHARP };

struct cpl_picture { const char *name; short w, h, fps; unsigned char stretch, tvofree; };
static const struct cpl_picture kCplPicture[CPL_PICS] = {
    {"sharp", 1280, 480, 0, 0, 0},
    {"balanced", 800, 320, 30, 1, 1},
};

/* What BMW's video output takes, and so the most without tvofree. Also offered to screen mirroring in the stretched modes:
 * its picture (at most 1040x480) is as large as in Sharp and never stretched. */
#define CPL_PIC_TVO_FPS 25

#endif
