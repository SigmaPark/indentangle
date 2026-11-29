#include <algorithm>
#include <cstddef>
#include <initializer_list>

#include "cases/Test_Aggregate.hpp"
#include "cases/Test_Block_Score.hpp"
#include "cases/Test_Blocks.hpp"
#include "cases/Test_Census.hpp"
#include "cases/Test_Compare.hpp"
#include "cases/Test_Holes.hpp"
#include "cases/Test_Profile.hpp"
#include "cases/Test_Range.hpp"
#include "cases/Test_Score.hpp"

auto main(int const, char const * const *)->int{
	std::initializer_list<bool(*)()> const  
		tests
		= {
			idtt::Test_Profile::test,
			idtt::Test_Blocks::test,
			idtt::Test_Block_Score::test,
			idtt::Test_Score::test,
			idtt::Test_Holes::test,
			idtt::Test_Census::test,
			idtt::Test_Aggregate::test,
			idtt::Test_Range::test,
			idtt::Test_Compare::test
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
