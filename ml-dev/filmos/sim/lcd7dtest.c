#include <assert.h>
#include "../fos_lcd7d.h"

int main(void)
{
    assert(lcd7_column(0) == 40 && lcd7_column(719) == 679);
    for (int x = 1; x < 720; x++) {
        int step = lcd7_column(x) - lcd7_column(x - 1);
        assert(step == 0 || step == 1);
    }
    assert(lcd7_edge(0) == 27 && lcd7_edge(480) == 453);
    assert(lcd7_source(27) == 0 && lcd7_source(452) == 479);
    for (int y = 0; y < 480; y++) {
        int src = lcd7_source(y);
        assert(src >= 0 && src < 480);
        if (y >= LCD7_PAD && y < LCD7_PAD + LCD7_H)
            assert(lcd7_edge(src) == y && lcd7_edge(src + 1) == y + 1);
    }
    /* Every possible partial redraw must sample within its own source rows. */
    for (int a = 0; a < 480; a++)
        for (int b = a + 1; b <= 480; b++)
            for (int d = lcd7_edge(a); d < lcd7_edge(b); d++)
                assert(lcd7_source(d) >= a && lcd7_source(d) < b);
    return 0;
}
