/*
 * mdlload.c - loading the models of the model table (model.c) all at once
 * or a step at a time, so a level can load while the attract or a cut
 * scene keeps drawing. ModelRecStream reads the files in 4 ms slices
 * through fload_partial; nothing calls it.
 *
 * Original object boundaries: functions 0x446CF0..0x44744F, no data.
 */
#include "abh.h"

/* Loads everything of r at once: its textures, its model and the display
 * list. */
// FUNCTION: ABH 0x446cf0
void ModelRecLoad(MODEL_REC *r)
{
    if (!(r->tex1Id & 0x1000) && !TexLoaded(r->tex1Id))
        TexLoad(r->tex1, r->tex1Id, 0);
    if (r->tex2Id && !(r->tex2Id & 0x1000) && !TexLoaded(r->tex2Id))
        TexLoad(r->tex2, r->tex2Id, 0);
    ModelLoadFile(&r->model, r);
    if (r->flags & 1)
        ModelCompile(&r->model);
    r->loaded = 1;
    if (g_memPool == 0)
        r->keep = 1;
}

/* One step of loading r per call: the first texture, the second texture,
 * the model, then the display list. The second step tests the first
 * texture's 0x1000 flag, not the second's. */
// FUNCTION: ABH 0x446e40
void ModelRecStep(MODEL_REC *r)
{
    if (!r->needed)
        return;
    switch (r->stage) {
    case 0:
        if (!(r->tex1Id & 0x1000))
            TexLoad(r->tex1, r->tex1Id, 0);
        break;
    case 1:
        if (!(r->tex1Id & 0x1000) && r->tex2Id)
            TexLoad(r->tex2, r->tex2Id, 0);
        break;
    case 2:
        ModelLoadFile(&r->model, r);
        break;
    case 3:
        if (r->flags & 1)
            ModelCompile(&r->model);
        r->loaded = 1;
        if (g_memPool == 0)
            r->keep = 1;
        break;
    }
    r->stage++;
}

/* Like ModelRecStep, but each file is read in slices: stages 0..2 load the
 * first texture, 3..5 the second and 6..8 the model. Textures already
 * loaded are skipped. */
// FUNCTION: ABH 0x446fd0
void ModelRecStream(MODEL_REC *r)
{
    int stage = r->stage;   /* unused */

    if (!r->needed)
        return;
    Unk42D1C0();
    switch (r->stage) {
    case 0:
        if (r->tex1Id & 0x1000) {
            r->stage = 3;
            return;
        }
        if (TexLoaded(r->tex1Id)) {
            r->stage = 3;
            return;
        }
        fload_open(r->tex1, &r->model.load);
        r->model.load.buf = TexUnkData();
        r->stage++;
        break;
    case 1:
        fload_partial(&r->model.load, 4000);
        if (r->model.load.state == FLOAD_DONE)
            r->stage++;
        break;
    case 2:
        TexFromTga((unsigned char *)r->model.load.buf, r->tex1Id, 0);
        r->stage++;
        break;
    case 3:
        if (r->tex2Id == 0) {
            r->stage = 6;
            return;
        }
        if (r->tex1Id & 0x1000) {
            r->stage = 6;
            return;
        }
        if (TexLoaded(r->tex2Id)) {
            r->stage = 6;
            return;
        }
        fload_open(r->tex2, &r->model.load);
        r->model.load.buf = TexUnkData();
        r->stage++;
        break;
    case 4:
        fload_partial(&r->model.load, 4000);
        if (r->model.load.state == FLOAD_DONE)
            r->stage++;
        break;
    case 5:
        TexFromTga((unsigned char *)r->model.load.buf, r->tex2Id, 0);
        r->stage++;
        break;
    case 6:
        fload_open(r->file, &r->model.load);
        r->model.load.buf = PoolAlloc(g_memPool, r->model.load.size);
        r->stage++;
        break;
    case 7:
        fload_partial(&r->model.load, 4000);
        if (r->model.load.state == FLOAD_DONE)
            r->stage++;
        break;
    case 8:
        ModelParse(r->model.load.buf, &r->model, r->tex1Id, r->tex2Id, r->flags);
        if (r->flags & 1)
            ModelCompile(&r->model);
        r->loaded = 1;
        if (g_memPool == 0)
            r->keep = 1;
        break;
    }
    Unk42D210(0x17);
}
