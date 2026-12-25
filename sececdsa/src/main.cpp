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

#include "ecdsa.hpp"
#include "field.hpp"
#include "point.hpp"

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

   // Demonstrate field arithmetic using Boost multiprecision
   //
   // Example: compute (Gx + Gx) mod p using the field module
   {
      sececdsa::boost_bigint a = sececdsa::GX;
      sececdsa::boost_bigint b = sececdsa::GX;
      sececdsa::boost_bigint sum = sececdsa::add_mod(a, b);

      std::cout << "Field arithmetic demo:\n";
      std::cout << "  Gx = " << a << "\n";
      std::cout << "  Gx + Gx mod p = " << sum << "\n";
      std::cout << "  (Gx + Gx) mod p == 2*Gx mod p: "
                << (sum == (2 * a) % sececdsa::P) << "\n";

      // Example: modular inverse of Gx
      try {
         sececdsa::boost_bigint inv = sececdsa::inv_mod(a, sececdsa::P);
         std::cout << "  Gx^-1 mod p = " << inv << "\n";
         std::cout << "  Gx * Gx^-1 mod p = " << sececdsa::mul_mod(a, inv)
                   << " (should be 1)\n";
      } catch (const std::exception& e) {
         std::cerr << "Field inverse error: " << e.what() << "\n";
      }
   }

   // Demonstrate point addition: compute 2*G
   {
      sececdsa::Point G{sececdsa::GX, sececdsa::GY};
      sececdsa::Point twoG = sececdsa::double_point(G);
      std::cout << "\nPoint arithmetic demo:\n";
      std::cout << "  G = (" << G.x << ", " << G.y << ")\n";
      std::cout << "  2*G = (" << twoG.x << ", " << twoG.y << ")\n";
      std::cout << "  2*G on curve: " << sececdsa::is_on_curve(twoG) << "\n";
   }

   // Demonstrate scalar multiplication: compute 10*G
   {
      sececdsa::Point G{sececdsa::GX, sececdsa::GY};
      sececdsa::boost_bigint k{10};
      sececdsa::Point tenG = sececdsa::scalar_mult(G, k);
      std::cout << "\n  10*G = (" << tenG.x << ", " << tenG.y << ")\n";
      std::cout << "  10*G on curve: " << sececdsa::is_on_curve(tenG) << "\n";
   }

   return 0;
} catch (const std::exception& error) {
   std::cerr << "Error: " << error.what() << '\n';
   return 1;
}
