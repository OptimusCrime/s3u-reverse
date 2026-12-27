// What our reading of films gives, as one number per film: all pictures as the screen takes them
// and all the sound. tools/check_films.py --hashes compares the numbers of two systems.
//
//   hash <film>...

#include "host/films/avi_file.h"
#include "host/films/film_picture.h"
#include "host/films/indeo5.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

namespace {

class Fnv {
public:
    template <typename Value>
    void Add(const std::vector<Value>& values) {
        for (const Value value : values) {
            hash_ = (hash_ ^ static_cast<std::uint16_t>(value)) * 0x100000001b3u;
        }
    }
    unsigned long long Value() const { return hash_; }

private:
    std::uint64_t hash_ = 0xcbf29ce484222325u;
};

}  // namespace

int main(int count, char** names) {
    for (int k = 1; k < count; ++k) {
        std::ifstream file(names[k], std::ios::binary);
        const auto film = s3re::films::ReadFilm({std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()});
        if (!film) {
            std::printf("not a film\n");
            return 1;
        }
        s3re::films::Indeo5Decoder decoder;
        std::vector<std::uint16_t> pixels;
        Fnv pictures, sound;
        int damaged = 0;
        for (std::size_t f = 0; f < film->frames.size(); ++f) {
            damaged += !decoder.Decode(film->Frame(f));
            if (const s3re::films::Picture* const picture = decoder.Current(); picture != nullptr) {
                s3re::films::DrawDoubled(*picture, pixels);
                pictures.Add(pixels);
            }
        }
        sound.Add(film->sound.samples);
        std::printf("%u pictures %016llx, %d damaged, sound of %u samples %016llx\n", static_cast<unsigned>(film->frames.size()),
                    pictures.Value(), damaged, static_cast<unsigned>(film->sound.samples.size()), sound.Value());
    }
}
