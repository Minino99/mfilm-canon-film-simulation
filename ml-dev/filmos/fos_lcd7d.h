/* Canon maps 720x480 indexed pixels to a 4:3 LCD on the original 7D.
 * 426 centered lines approximate 480*8/9. Round both ends identically
 * for partial redraws, including single-line transitions. */
#ifndef FOS_LCD7D_H
#define FOS_LCD7D_H
enum { LCD7_H = 426, LCD7_PAD = (480 - LCD7_H) / 2 };

/* Fill the 4:3 panel from the middle 640 of 720 columns. */
static inline int lcd7_column(int x) { return 40 + (x * 8 + 4) / 9; }

static inline int lcd7_edge(int src)
{
    return LCD7_PAD + (src * LCD7_H + 239) / 480;
}

static inline int lcd7_source(int dst)
{
    if (dst < LCD7_PAD) return 0;
    if (dst >= LCD7_PAD + LCD7_H) return 479;
    return ((dst - LCD7_PAD) * 480 + 240) / LCD7_H;
}
#endif
