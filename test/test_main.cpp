#include <algorithm>
#include <cstddef>
#include <initializer_list>

#include "cases/Test_Blocks.hpp"
#include "cases/Test_Profile.hpp"

auto main(int const, char const * const *)->int{
	std::initializer_list<bool(*)()> const  
		tests
		= {
			idtt::Test_Profile::test,
			idtt::Test_Blocks::test
		}
	;

	std::size_t const  
		failed
		= std::count_if(
			tests.begin(), tests.end(), [](auto const test)->bool{ return !test(); }
		)
	;

	return failed == 0 ? 0 : 1;
}
