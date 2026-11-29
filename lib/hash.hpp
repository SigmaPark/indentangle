#pragma once

#include <cstdint>
#include <string>

namespace idt{
	class Fnv1a{
	public:
		auto add(std::string const &s)->Fnv1a &{
			for(char const c : s){
				_byte( static_cast<unsigned char>(c) );
			}

			_byte(0);

			return *this;
		}

		auto add(std::uint64_t const v)->Fnv1a &{
			for(int shift = 0; shift < 64; shift += 8){
				_byte( static_cast<unsigned char>(v >> shift & 0xFF) );
			}

			return *this;
		}

		auto value() const->std::uint64_t{ return _h; }

	private:
		std::uint64_t _h = 14695981039346656037ULL;

		void _byte(unsigned char const b){
			_h ^= b;
			_h *= 1099511628211ULL;
		}
	};
}
