#pragma once

// **************** NanaZip Modification Start ****************
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

class CXZipSha256
{
  BCRYPT_ALG_HANDLE _algorithm = NULL;
  BCRYPT_HASH_HANDLE _hash = NULL;

public:
  static constexpr unsigned kSize = 32;
  CXZipSha256() = default;
  CXZipSha256(const CXZipSha256 &) = delete;
  CXZipSha256 &operator=(const CXZipSha256 &) = delete;

  ~CXZipSha256()
  {
    if (_hash)
      BCryptDestroyHash(_hash);
    if (_algorithm)
      BCryptCloseAlgorithmProvider(_algorithm, 0);
  }

  bool Begin()
  {
    if (_hash)
    {
      BCryptDestroyHash(_hash);
      _hash = NULL;
    }
    if (!_algorithm && !BCRYPT_SUCCESS(
        BCryptOpenAlgorithmProvider(&_algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0)))
      return false;
    return BCRYPT_SUCCESS(BCryptCreateHash(_algorithm, &_hash, NULL, 0, NULL, 0, 0));
  }

  bool Update(BYTE *bytes, ULONG size)
  {
    return BCRYPT_SUCCESS(BCryptHashData(_hash, bytes, size, 0));
  }

  bool Finish(BYTE (&digest)[kSize])
  {
    return BCRYPT_SUCCESS(BCryptFinishHash(_hash, digest, kSize, 0));
  }
};
// **************** NanaZip Modification End ****************
