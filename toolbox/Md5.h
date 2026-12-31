/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
--------------------------------------------------------------------------------

Implements the MD5 algorithm, as described in RFC 1321 and summarised in
https://en.wikipedia.org/wiki/MD5#Algorithm

This function is not cryptographically secure, so only use when security
is not a requirement.  Typical use cases include data integrity checks.

The implementations are specifically geared towards low-memory embedded devices,
so the padding is done on-the-fly instead of a pre-processing step.
------------------------------------------------------------------------------*/

#ifndef toolbox_Md5_h
#define toolbox_Md5_h
//------------------------------------------------------------------------------

#include <stdint.h>
#include <string>
//------------------------------------------------------------------------------

namespace toolbox{
    class Md5 {
        private: // Internal parameters used to reduce function call parameter numbers
            const uint8_t* data;          // Points to the input data
            uint32_t       length;        // The length of the input data
            uint32_t       padded_length; // The length that the data should be padded to
        //----------------------------------------------------------------------------

        private: // Helper functions
            uint8_t md5_byte (uint32_t byte_index);
            void    md5_block(uint32_t block_index, uint32_t* block);

            std::string to_string(const uint32_t* digest);
        //--------------------------------------------------------------------------

        public: // Public interface
            void digest(const uint8_t* data, uint32_t length, uint32_t* result);
            void digest(const char*    data,                  uint32_t* result);

            std::string digest(const uint8_t* data, uint32_t length);
            std::string digest(const char*    data);
    };
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------

