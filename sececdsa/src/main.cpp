#include <boost/program_options.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/rand.h>
#include <string>
#include <vector>

namespace {

constexpr std::size_t sha256_size{32};

namespace po = boost::program_options;

using Bytes = std::vector<unsigned char>;
using Digest = std::array<unsigned char, sha256_size>;

struct ProgramOptions {
   ProgramOptions()
   : show_help{false} {}

   bool show_help;
};

std::string openssl_error_message() {
   const auto error_code = ERR_get_error();

   if (error_code == 0) {
      return "OpenSSL did not provide additional error information";
   }

   std::array<char, 256> buffer{};
   ERR_error_string_n(error_code, buffer.data(), buffer.size());

   return buffer.data();
}

Bytes generate_system_entropy(std::size_t byte_count) {
   Bytes entropy(byte_count);

   // RAND_priv_bytes() obtains bytes from OpenSSL's private CSPRNG.
   //
   // On supported systems, OpenSSL seeds this generator from the operating
   // system's random facility. If secure randomness cannot be obtained, the
   // program must stop rather than substitute a weaker fallback.
   //
   // This program therefore does not:
   //
   //   * traverse or hash ordinary files;
   //   * use std::random_device;
   //   * use std::mt19937;
   //   * open /dev/random directly.
   if (RAND_priv_bytes(entropy.data(), static_cast<int>(entropy.size())) != 1) {
      throw std::runtime_error{"RAND_priv_bytes failed: " +
                               openssl_error_message()};
   }

   return entropy;
}

void add_command_line_options(po::options_description& description,
                              ProgramOptions& options) {
   description.add_options()("help,h", po::bool_switch(&options.show_help),
                             "display this help and exit");
}

void print_help(const std::string& program_name) {
   ProgramOptions options{};
   po::options_description description{"Options"};

   add_command_line_options(description, options);

   std::cout << "Usage: " << program_name << " [options]\n\n"
             << description << '\n';
}

ProgramOptions parse_command_line(int argc, char* argv[]) {
   ProgramOptions options{};

   po::options_description description{"Options"};
   add_command_line_options(description, options);

   po::variables_map variables;
   po::store(po::parse_command_line(argc, argv, description), variables);
   po::notify(variables);

   return options;
}

} // namespace

int main(int argc, char* argv[]) try {
   ProgramOptions options{};
   options = parse_command_line(argc, argv);

   if (options.show_help) {
      print_help(argv[0]);
      return 0;
   }

   return 0;
} catch (const std::exception& error) {
   std::cerr << "Error: " << error.what() << '\n';
   return 1;
}
