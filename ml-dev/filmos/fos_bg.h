/* Custom development. Owned by film_main outside the UI and by the
 * gallery while it is open. Jobs survive a restart, decoder RAM does not. */
#define BG_CAP 12
struct bg_record {
    uint32_t version, order, id;
    struct fos_instant_job shot;
    uint32_t check;
};
static struct bg_record queue_bg[BG_CAP];
static int bg_loaded, active_bg = -1, bg_progress, bg_bytes, bg_tries;
static unsigned bg_after, bg_serial;
static unsigned char bg_failed[BG_CAP];
static struct fos_dev *bg_dev;
static struct fos_print bg_view;
static char bg_jpg[128], bg_print[128], bg_tmp_j[128], bg_tmp_p[128];

static uint32_t bg_check(const struct bg_record *r)
{
    const unsigned char *p = (const unsigned char *) r;
    uint32_t h = 2166136261u;
    for (unsigned i = 0; i < sizeof(*r) - sizeof(r->check); i++)
        h = (h ^ p[i]) * 16777619u;
    return h;
}

static void bg_path(char *path, int slot, const char *ext)
{
    snprintf(path, 128, "%sML/BGQUEUE/Q%02d.%s", fos_port_card(), slot, ext);
}

static int bg_read(int slot, struct bg_record *r)
{
    char path[128];
    bg_path(path, slot, "JOB");
    if (fos_port_size(path) < 0) return 0;
    void *f = fos_port_open(path, 0);
    if (!f) return -1;
    int n = fos_port_read(f, r, sizeof(*r));
    fos_port_close(f);
    const struct fos_instant_job *j = &r->shot;
    if (n != sizeof(*r) || r->version != 1 || !r->order || r->check != bg_check(r) ||
        j->film < 0 || j->film >= fos_nfilms || j->folder < 100 || j->folder > 999 ||
        j->file < 1 || j->file > 9999 || r->id / 100 != (unsigned)(j->folder * 10000 + j->file) ||
        j->size < 0 || j->size >= FOS_SIZES || j->raw[sizeof(j->raw)-1] ||
        j->when[sizeof(j->when)-1] || j->aperture[sizeof(j->aperture)-1] ||
        strncmp(j->raw, fos_port_card(), strlen(fos_port_card())) || strstr(j->raw, "..") ||
        !strstr(j->raw, "DCIM/") || !strstr(j->raw, ".CR2")) return -1;
    return 1;
}

static void bg_load(void)
{
    if (bg_loaded) return;
    for (int i = 0; i < BG_CAP; i++)
    {
        struct bg_record r;
        int valid = bg_read(i, &r);
        if (valid < 0) { bg_failed[i] = 1; fos_port_log("Custom: damaged queue entry"); }
        if (valid != 1) continue;
        queue_bg[i] = r;
        if (r.order > bg_serial) bg_serial = r.order;
    }
    bg_loaded = 1;
}

int fos_bg_count(void)
{
    int n = 0;
    for (int i = 0; i < BG_CAP; i++) if (queue_bg[i].order && !bg_failed[i]) n++;
    return n;
}

int fos_bg_enqueue(const struct fos_instant_job *j)
{
    bg_load();
    int slot = -1;
    char path[128], print[128], jpeg[128];
    for (int i = 0; i < BG_CAP; i++)
    {
        if (queue_bg[i].order && !strcmp(queue_bg[i].shot.raw, j->raw)) return 1;
        if (!queue_bg[i].order && !bg_failed[i] && slot < 0) slot = i;
    }
    if (slot < 0) return 0;
    snprintf(path, sizeof(path), "%sML/BGQUEUE", fos_port_card());
    if (fos_port_mkdir(path) < 0) return 0;
    int id = instant_output(jpeg, print, j);
    if (!id) return 0;
    struct bg_record r = {0}, verify;
    r.version = 1;
    r.order = ++bg_serial;
    r.id = id;
    r.shot = *j;
    r.check = bg_check(&r);
    bg_path(path, slot, "JOB");
    if (fos_port_size(path) >= 0) return 0;
    void *f = fos_port_open(path, 1);
    if (!f) return 0;
    int n = fos_port_write(f, &r, sizeof(r));
    fos_port_close(f);
    if (n != sizeof(r) || bg_read(slot, &verify) != 1 || verify.check != r.check)
    { bg_failed[slot] = 1; return 0; }
    queue_bg[slot] = r;
    return 1;
}

void fos_bg_pause(void)
{
    if (bg_dev) { fos_dev_free(bg_dev); fos_dev_release(); }
    bg_dev = 0;
    bg_view.px = 0;
    active_bg = -1;
    bg_progress = bg_bytes = bg_tries = 0;
    bg_after = 0;
}

static int bg_end(int ok)
{
    int i = active_bg;
    char path[128];
    bg_path(path, i, "JOB");
    if (ok && fos_port_remove(path) == 0) queue_bg[i].order = 0;
    else { bg_failed[i] = 1; ok = 0; }
    fos_bg_pause();
    fos_port_log(ok ? "Custom saved" : "Custom job deferred");
    return ok ? 1 : -1;
}

/* Publish only finished files. Restart between the two moves is harmless. */
static int bg_commit(void)
{
    if (!fos_jpeg_whole(bg_jpg) &&
        (!fos_jpeg_whole(bg_tmp_j) || !fos_bg_publish(bg_tmp_j, bg_jpg))) return bg_end(0);
    if (!fos_print_whole(bg_print) &&
        (!fos_print_whole(bg_tmp_p) || !fos_bg_publish(bg_tmp_p, bg_print))) return bg_end(0);
    return bg_end(fos_jpeg_whole(bg_jpg) && fos_print_whole(bg_print));
}

int fos_bg_tick(void)
{
    bg_load();
    if (active_bg < 0)
    {
        for (int i = 0; i < BG_CAP; i++)
            if (!bg_failed[i] && queue_bg[i].order &&
                (active_bg < 0 || queue_bg[i].order < queue_bg[active_bg].order)) active_bg = i;
        if (active_bg < 0) return 0;
        gallery_paths(queue_bg[active_bg].id, bg_print, bg_jpg);
        bg_path(bg_tmp_j, active_bg, "JPG");
        bg_path(bg_tmp_p, active_bg, "FOS");
        if (fos_jpeg_whole(bg_jpg) && (fos_print_whole(bg_print) || fos_print_whole(bg_tmp_p)))
            return bg_commit();
    }
    struct fos_instant_job *j = &queue_bg[active_bg].shot;
    if (!bg_dev)
    {
        unsigned now = fos_port_ms();
        if (bg_after && (int)(now - bg_after) < 0) return 0;
        int bytes = fos_port_size(j->raw);
        if (bytes <= 0)
        {
            char *base = strrchr(j->raw, '/');
            if (base && base[1] == 'I')
            {
                base[1] = '_';
                bytes = fos_port_size(j->raw);
                if (bytes <= 0) base[1] = 'I';
            }
        }
        if (bytes <= 0 || bytes != bg_bytes)
        {
            if (++bg_tries > 30) return bg_end(0);
            bg_bytes = bytes;
            bg_after = now + 200;
            return 0;
        }
        char cache[96];
        fos_lab_cache_dir(cache, sizeof(cache));
        fos_dev_cache(cache);
        bg_dev = fos_dev_start(j->raw, bg_tmp_p, j->film, 1, j->when, j->aperture);
        if (!bg_dev) { fos_dev_release(); return bg_end(0); }
        fos_dev_early_preview(bg_dev, &bg_view);
        fos_dev_jpeg(bg_dev, bg_tmp_j);
        if (j->size > FOS_SIZE_S) fos_dev_big(bg_dev, j->size, 0);
        if (j->stamp) fos_dev_stamp(bg_dev, 1);
    }
    bg_progress = fos_dev_step(bg_dev, 30);
    if (bg_progress < 0) return bg_end(0);
    if (bg_progress == 1000)
    {
        if (!fos_jpeg_whole(bg_tmp_j) || !fos_print_whole(bg_tmp_p)) return bg_end(0);
        return bg_commit();
    }
    return 0;
}
/* The UI owns both buffers here. Decode into a small luminance image until
 * the colour print is available, then show that exact print during encoding. */
static void bg_live(void)
{
    char line[96];
    struct fos_instant_job *j = &queue_bg[active_bg].shot;
    if (bg_view.px)
    {
        fos_port_photo((const uint8_t (*)[3])bg_view.pal, FOS_PRINT_COLOURS, 256);
        memcpy(cv->px, bg_view.px, FOS_W * FOS_H);
    }
    else
    {
        uint8_t gray[240][3];
        for (int i = 0; i < 240; i++) memset(gray[i], i * 255 / 239, 3);
        fos_port_photo((const uint8_t (*)[3])gray, 240, 256);
        if (bg_dev && fos_dev_preview(bg_dev, ui_bg, 180, 120))
        {
            for (int y = 0; y < FOS_H; y++)
            {
                uint8_t *o = cv->px + y * FOS_W;
                if (y & 3) memcpy(o, o - FOS_W, FOS_W);
                else for (int x = 0; x < 180; x++)
                    memset(o + x * 4, 1 + ui_bg[(y >> 2) * 180 + x] * 239 / 255, 4);
            }
        }
        else if (!bg_dev || bg_progress < 800) memset(cv->px, PX_BLACK, FOS_W * FOS_H);
    }
    memset(cv->px, PX_PANEL, 36 * FOS_W);
    memset(cv->px + (FOS_H - 36) * FOS_W, PX_PANEL, 36 * FOS_W);
    snprintf(line, sizeof(line), "%03d / %04d   %s", j->folder, j->file, fos_films[j->film].name);
    ui_photo_text(&fos_font_sm, 28, 24, line, 1, 0);
    snprintf(line, sizeof(line), "%d waiting", fos_bg_count() - 1);
    ui_photo_text(&fos_font_sm, 692, 24, line, 0, 2);
    snprintf(line, sizeof(line), "%s   %d%%", bg_view.px ? "Saving JPEG" : "Developing", bg_progress / 10);
    ui_photo_text(&fos_font_sm, 28, 463, line, 1, 0);
    ui_photo_text(&fos_font_sm, 692, 463, "SET  Photos", 0, 2);
    memset(cv->px + (FOS_H - 39) * FOS_W, PX_AMBER, bg_progress * FOS_W / 1000);
    ui_instant_present();
}

void fos_bg_gallery(void)
{
    bg_load();
    int browse = 1, last = -1, colour = 0;
    unsigned next = 0;
    while (fos_bg_count() && !fos_port_abort())
    {
        int key = fos_port_key();
        if (key == FK_MENU || key == FK_HOME || key == FK_PLAY) { browse = 0; break; }
        if (key == FK_SET || key == FK_LEFT || key == FK_WHEEL_L) break;
        int result = fos_bg_tick();
        if (result < 0)
        {
            fos_port_palette();
            instant_status("Job paused. Check RAW and card", -1);
            instant_wait(1400);
        }
        if (result) { last = -1; colour = 0; continue; }
        unsigned now = fos_port_ms();
        if (active_bg >= 0 && (last != active_bg || (int)(now - next) >= 0 || (!colour && bg_view.px)))
        {
            if (last != active_bg) memset(cv->px, PX_BLACK, FOS_W * FOS_H);
            if (last != active_bg) fos_port_log("Custom live preview");
            if (!colour && bg_view.px) fos_port_log("Custom colour ready");
            colour = bg_view.px != 0;
            last = active_bg;
            bg_live();
            next = now + 150;
        }
        fos_port_sleep(10);
    }
    fos_port_palette();
    if (browse && !fos_port_abort()) instant_gallery();
}
