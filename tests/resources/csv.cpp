#include "../check.hpp"
#include "../temp_directory.hpp"

#include <tesract/resources/document.hpp>
#include <tesract/resources/measurements.hpp>

#include <array>
#include <limits>
#include <locale>
#include <sstream>

int main()
{
    using namespace tesract;
    using resources::Measurement;
    TempDirectory directory;
    const auto path = directory.path / "measurements.csv";
    const std::array rows{Measurement{0.01, -0.2, 0.3, 1234.5678901234567, -9.81, 3.0},
        Measurement{0.02, 0.0, 2.0, 3.0, 4.0, 5.0}};
    check(std::holds_alternative<std::monostate>(resources::export_measurements_csv(path, rows)),
        "Export recorded measurements");
    const auto saved = std::get<std::string>(resources::load_document(path));
    std::istringstream text(saved);
    text.imbue(std::locale::classic());
    std::string line;
    std::getline(text, line);
    check(line == "time_s,momentum_x_kg_m_s,momentum_y_kg_m_s,kinetic_energy_j,gravitational_energy_j,elastic_energy_j",
        "CSV columns are named and ordered");
    for (const auto& expected : rows) {
        check(static_cast<bool>(std::getline(text, line)), "An ordered row is present");
        std::istringstream row(line);
        row.imbue(std::locale::classic());
        std::array<double, 6> actual{};
        for (std::size_t i = 0; i < actual.size(); ++i) {
            char delimiter{};
            check(static_cast<bool>(row >> actual[i]), "Read a numeric column");
            if (i + 1 < actual.size()) {
                check(static_cast<bool>(row >> delimiter) && delimiter == ',', "Fields are separated by commas");
            }
        }
        check(Measurement{actual[0], actual[1], actual[2], actual[3], actual[4], actual[5]} == expected,
            "Each double round-trips exactly");
    }
    check(!std::getline(text, line), "There are no extra rows");

    auto invalid = rows;
    invalid[1].kinetic_energy = std::numeric_limits<double>::quiet_NaN();
    check(std::holds_alternative<core::Error>(resources::export_measurements_csv(path, invalid))
            && std::get<std::string>(resources::load_document(path)) == saved,
        "Non-finite input leaves the previous export intact");
    check(std::holds_alternative<std::monostate>(resources::export_measurements_csv(path, {})),
        "Export an empty history");
    check(std::get<std::string>(resources::load_document(path)) == saved.substr(0, saved.find('\n') + 1),
        "An empty history exports its header only");
}
