// stands in for SuperTuxKart's enciphering (src/network/crypto_*.hpp): there is no network here, so nothing is ever sent
#pragma once
#include <enet/enet.h>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
class BareNetworkString; class NetworkString;
struct Crypto {
  static std::string base64(const std::vector<uint8_t> &) { return ""; }
  static std::vector<uint8_t> decode64(std::string) { return {}; }
  static std::array<uint8_t, 32> sha256(const std::string &) { return {}; }
  static std::unique_ptr<Crypto> getClientCrypto(size_t = 4) { return nullptr; }
  static void initClientAES() {} static void resetClientAES() {}
  static const std::string &getClientKey() { static const std::string none; return none; }
  static const std::string &getClientIV() { return getClientKey(); }
  Crypto(const std::vector<uint8_t> &, const std::vector<uint8_t> &, size_t = 4) {}
  bool encryptConnectionRequest(BareNetworkString &) { return false; } bool decryptConnectionRequest(BareNetworkString &) { return false; }
  ENetPacket *encryptSend(BareNetworkString &, bool) { return nullptr; } NetworkString *decryptRecieve(ENetPacket *) { return nullptr; } };
