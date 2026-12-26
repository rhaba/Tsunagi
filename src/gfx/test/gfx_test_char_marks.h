/* An addon's outline round a character, marked in the stencil the characters' mask shares (gfx_d3d12_cmask.h): FarplaneUI marks
 * each piece of the model in the low bits, draws it in one colour shifted round a circle where the marks aren't, and the game's
 * piece goes over it. gfx_test.c includes it, after the scene effects' helpers. */
#pragma once

/* a piece of a character (its quad in view space, z the distance ahead), as `st` says: the game's own (0), an outline's mark, or a ring */
enum { PIECE_GAME, PIECE_MARK, PIECE_RING };
static void char_piece(const float q[4][3], uint32_t color, int st, float dx, float dy)
{
    GfxDraw d;
    float v[4][3];
    defaults(&d);
    memcpy(d.u.wvp, g_sproj, 64);
    for (int r = 0; r < 4; ++r) /* clip.xy += (dx, dy) * clip.w */
        d.u.wvp[4 * r] += dx * d.u.wvp[4 * r + 3], d.u.wvp[4 * r + 1] += dy * d.u.wvp[4 * r + 3];
    d.u.vp[2] = d.u.vp[3] = SS;
    memcpy(d.vp, SVP, sizeof SVP);
    d.vs.el[0] = (GfxElem){ 1, 0, GFX_FLOAT3, 0 };
    d.u.stride[0] = 12;
    d.fs.st[0] = (GfxStage){ 2, 3, 1, 1, 2, 3, 1, 1, 1, 0, 0, 2 }; /* SELECTARG1(TFACTOR) */
    for (int i = 0; i < 3; ++i)
        d.u.tfactor[i] = ((color >> (16 - 8 * i)) & 255) / 255.0f;
    d.depth.zenable = 1, d.depth.zwrite = st == PIECE_GAME, d.depth.zfunc = 4;
    d.is_char = 1;
    if (st != PIECE_GAME)
    {
        d.depth.stencil = 1, d.depth.sfail = d.depth.szfail = 1, d.depth.spass = 3; /* KEEP, KEEP, REPLACE */
        d.depth.sfunc = st == PIECE_MARK ? 8 : 6;                                   /* ALWAYS, NOTEQUAL */
        d.depth.sread = d.depth.swrite = 0x0F, d.stencil_ref = 1;
    }
    if (st == PIECE_MARK)
        d.pipe.blend = 1, d.pipe.src = 1, d.pipe.dst = 2, d.pipe.op = 1; /* ZERO, ONE: the colour as it was */
    for (int i = 0; i < 4; ++i)
        v[i][0] = q[i][0], v[i][1] = q[i][1], v[i][2] = q[i][2] * g_sz;
    d.data[0] = v, d.size[0] = sizeof v;
    d.prim = GFX_TRIANGLESTRIP, d.count = 2;
    gfx_draw(&d);
}

static void outlined_piece(const float q[4][3])
{
    char_piece(q, 0, PIECE_MARK, 0, 0);
    for (int i = 0; i < 8; ++i)
    {
        const float a = 6.2831853f * ((float)i + 0.5f) / 8.0f, r = 2.0f * 3.0f / SS; /* 3 pixels */
        char_piece(q, 0xFFFF0000u, PIECE_RING, r * cosf(a), r * sinf(a));
    }
    char_piece(q, 0xFF00FF00u, PIECE_GAME, 0, 0);
}

/* Two pieces side by side have one outline, round both of them: none along the seam. Both before the scene's effects, and after
 * them, where the marks were cleared at every piece. And the characters' mask keeps a character drawn before the outline, which
 * clears the stencil for itself. */
static void test_scene_char_marks(void)
{
    static const float left[4][3] = { { -1, 1, 4 }, { 0, 1, 4 }, { -1, -1, 4 }, { 0, -1, 4 } }; /* 48..63 across, 48..79 down */
    static const float right[4][3] = { { 0, 1, 4 }, { 1, 1, 4 }, { 0, -1, 4 }, { 1, -1, 4 } };  /* 64..79 */
    static const float other[4][3] = { { -3, 1, 4 }, { -2, 1, 4 }, { -3, -1, 4 }, { -2, -1, 4 } }; /* 16..31: no outline */
    float wall[4][3] = { { -8, 8, 6 }, { 8, 8, 6 }, { -8, -8, 6 }, { 8, -8, 6 } };
    fx_only("ao", 0.8f);
    gfx_fx_set("ao_chars", 0.5f); /* asks for the mask */
    for (int late = 1; late >= 0; --late) /* (after them first: before them, an addon's stencil ended the marks for good) */
    {
        scene_begin(1, 0xFF000000u);
        scene_quad(wall, 0xFF0000FFu);
        if (late)
            scene_end(NULL, 0);
        gfx_clear(0, NULL, 4, 0, 1.0f, 0, SVP);
        outlined_piece(left);
        outlined_piece(right);
        gfx_tex_read(g_srt, 0, 0, g_spx, SS * 4);
        int seam = 0;
        for (int x = 50; x <= 77; ++x)
            seam += spx(x, 64, 16) > 100;
        CHECK(!seam, "char marks (%s the effects): %d pixels of outline inside the character (want none)", late ? "after" : "before", seam);
        CHECK(spx(46, 64, 16) > 200 && spx(81, 64, 16) > 200, "char marks (%s the effects): no outline round it (%u, %u)",
            late ? "after" : "before", spx(46, 64, 16), spx(81, 64, 16));
        gfx_present(NULL);
    }
    /* Render visual 19 (the mask over the picture in grey): a character drawn before an outline is in it as with no outline */
    uint32_t seen[2], bare = 0;
    gfx_fx_set("debug", 19.0f);
    for (int outlined = 0; outlined < 2; ++outlined)
    {
        scene_begin(1, 0xFF000000u);
        scene_quad(wall, 0xFF808080u);
        char_piece(other, 0xFF808080u, PIECE_GAME, 0, 0);
        if (outlined)
        {
            gfx_clear(0, NULL, 4, 0, 1.0f, 0, SVP);
            outlined_piece(left);
        }
        scene_end(NULL, 0);
        seen[outlined] = g_spx[64 * SS + 24], bare = g_spx[20 * SS + 100];
        gfx_present(NULL);
    }
    CHECK(seen[0] != bare, "char marks: the mask doesn't show a character (%08x, the wall %08x)", seen[0], bare);
    CHECK(seen[1] == seen[0], "char marks: a character before an outline fell out of the mask (%08x, want %08x)", seen[1], seen[0]);
    gfx_fx_set("debug", 0.0f);
    gfx_fx_set("ao_chars", 1.0f);
}
