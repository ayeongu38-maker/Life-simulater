#include "SaveFile.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace {
// 손상된 난수 데이터(누락, 범위 밖 상태/인덱스, 뒤에 붙은 쓰레기)를 먼저 거른다.
bool readEngine(std::istream& input, std::mt19937& engine) {
    const std::string data{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    std::istringstream numbers(data);
    unsigned long long word = 0;
    bool nonzero = false;
    for (std::size_t i = 0; i < std::mt19937::state_size; ++i) {
        if (!(numbers >> word) || word > std::mt19937::max()) return false;
        if (word != 0) nonzero = true;
    }
    if (!nonzero) return false;
    numbers >> std::ws;
    if (!numbers.eof()) {
        if (!(numbers >> word) || word > std::mt19937::state_size) return false;
        numbers >> std::ws;
        if (!numbers.eof()) return false;
    }
    std::istringstream actual(data);
    if (!(actual >> engine)) return false;
    actual >> std::ws;
    return actual.eof();
}
}

bool SaveFile::write(const fs::path& path, const Player& p, const std::mt19937& rng) {
    if (!p.isValid()) return false;
    fs::path temporary = path;
    temporary += ".tmp";
    std::error_code error;
    if (fs::is_symlink(temporary, error)) return false;
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << "LIFE4 " << std::quoted(p.name) << ' ' << p.country.id << ' ' << p.ageMonths
        << ' ' << p.health << ' ' << p.happiness << ' ' << p.social << ' ' << p.family
        << ' ' << p.skill << ' ' << p.balance << ' ' << p.householdTier << '\n';
    out << static_cast<int>(p.pending) << ' ' << p.dueMonth << ' ' << p.journal.size() << '\n';
    for (const auto& entry : p.journal) out << entry.month << ' ' << static_cast<int>(entry.what) << '\n';
    out << rng << '\n';
    out.close();
    if (out) {
        fs::rename(temporary, path, error);  // 두 파일은 같은 폴더에 있다.
        if (!error) return true;
    }
    fs::remove(temporary, error);  // 기존 저장본은 지우지 않는다.
    return false;
}

bool SaveFile::read(const fs::path& path, const std::vector<Country>& countries,
                    Player& player, std::mt19937& rng) {
    std::error_code error;
    const auto bytes = fs::file_size(path, error);
    if (error || bytes > 64 * 1024) return false;
    std::ifstream in(path, std::ios::binary);
    Player candidate;
    std::mt19937 engine;
    std::string tag, id;
    if (!(in >> tag) || (tag != "LIFE1" && tag != "LIFE2" && tag != "LIFE3" && tag != "LIFE4")) return false;
    in >> std::ws;
    if (in.peek() != '"') return false;
    if (!(in >> std::quoted(candidate.name) >> id >> candidate.ageMonths
             >> candidate.health >> candidate.happiness >> candidate.social
             >> candidate.family >> candidate.skill >> candidate.balance)) return false;
    if ((tag == "LIFE3" || tag == "LIFE4") && (!(in >> candidate.householdTier) || candidate.householdTier < 0 || candidate.householdTier > 8)) return false;
    if (tag != "LIFE1") {
        int pending, count;
        if (!(in >> pending >> candidate.dueMonth >> count) || pending < 0 || pending > (tag == "LIFE4" ? 4 : 2)
            || count < 0 || count > static_cast<int>(Memory::Count)) return false;
        candidate.pending = static_cast<Pending>(pending);
        for (int i = 0; i < count; ++i) {
            int month, code;
            if (!(in >> month >> code) || code < 0 || code >= static_cast<int>(Memory::Count)) return false;
            candidate.journal.push_back({month, static_cast<Memory>(code)});
        }
    }
    const auto country = std::find_if(countries.begin(), countries.end(),
        [&](const Country& c) { return c.id == id; });
    if (country == countries.end() || !readEngine(in, engine)) return false;
    candidate.country = *country;
    if (!candidate.isValid()) return false;
    // 모든 검사가 끝나기 전에는 현재 인생과 난수 상태를 바꾸지 않는다.
    player = candidate;
    rng = engine;
    return true;
}
