// PaintLib's CPicDecoder::MakeBmp (libs-r11; re/picture_code.md):
//
//   0x005a4ba0 MakeBmp(CDataSource* source, CBmp* bitmap, int bppWanted)
//              thiscall, ret 0xc: stores the source (+4), the bitmap (+8),
//              no palette yet (+0xc), the wanted depth (+0x10) and the busy
//              flag (+0x14 = 1), calls the decoder's DoDecode (vtable slot
//              0xc), then frees the decoder's palette (operator delete, if
//              set; the pointer is left as it is) and clears the busy flag.
//              Its catch (...) does the same (busy flag first) and rethrows;
//              ours runs it in a __finally on the way out of a throw, which
//              differs only for an exception nobody catches (the original
//              would run it before the crash).
// EAX is not used by the callers (CPicDecoder::MakeBmpFromFile 0x5a4a00 and
// the lobby banner).

#include "thirdparty/paintlib_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::thirdparty {

void __fastcall CPicDecoder_MakeBmp(CPicDecoder* self, void* edx, CDataSource* source, CBmp* bitmap, std::int32_t bppWanted);

using MakeBmpFn = decltype(&CPicDecoder_MakeBmp);
S3RE_HOOK(0x005a4ba0, CPicDecoder_MakeBmp, MakeBmpFn, Original_CPicDecoder_MakeBmp, CPicDecoder_MakeBmp);

// Purpose: Decodes a picture from a data source into a bitmap (PaintLib;
// the lobby's banner PNG).
void CPicDecoder::MakeBmp(CDataSource* dataSource, CBmp* target, std::int32_t bppWanted) {
    bitmap = target;
    source = dataSource;
    palette = nullptr;
    dest_bpp = bppWanted;
    busy = 1;
    S3RE_TRY {
        DoDecode();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // the catch (...) 0x5a4c14
            busy = 0;
            if (palette != nullptr) {
                msvc6::GameOperatorDelete(palette);
            }
        }
    } S3RE_END;
    if (palette != nullptr) {
        msvc6::GameOperatorDelete(palette);
    }
    busy = 0;
}

void __fastcall CPicDecoder_MakeBmp(CPicDecoder* self, void* /*edx*/, CDataSource* source, CBmp* bitmap,
                                    std::int32_t bppWanted) {
    self->CPicDecoder::MakeBmp(source, bitmap, bppWanted);
}

}  // namespace s3re::thirdparty
