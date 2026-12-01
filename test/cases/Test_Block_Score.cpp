#include "Test_Block_Score.hpp"

#include "../idt_case.hpp"

static auto Spec_table()->void{
	idt::Params const params = idt::Default_params();

	H2U_ASSERT(  idtt::Near( idt::Block_score(30, params), 99.75 )  );
	H2U_ASSERT(  idtt::Near( idt::Block_score(80, params), 98.22 )  );
	H2U_ASSERT(  idtt::Near( idt::Block_score(150, params), 93.75 )  );
	H2U_ASSERT(  idtt::Near( idt::Block_score(300, params), 75.00 )  );
	H2U_ASSERT(  idtt::Near( idt::Block_score(600, params), 0.00 )  );
	H2U_ASSERT(  idtt::Near( idt::Block_score(1200, params), -300.00 )  );
}

static auto Zero_area()->void{
	H2U_ASSERT( idt::Block_score(0, idt::Default_params()) == 100.0 );
}

static auto Custom_params()->void{
	H2U_ASSERT(  idtt::Near( idt::Block_score(300, idt::Params{ 600, 1 }), 50.00 )  );
	H2U_ASSERT(  idtt::Near( idt::Block_score(150, idt::Params{ 300, 2 }), 75.00 )  );
}

static auto Measured_shapes()->void{
	idt::Report const deep = idtt::Run( idtt::Function_body(3, 50) );
	idt::Report const long_one = idtt::Run( idtt::Function_body(1, 1200) );

	H2U_ASSERT(deep.blocks.size() == 3);
	H2U_ASSERT(deep.blocks.back().area == 150);
	H2U_ASSERT( idtt::Near(deep.blocks.back().score, 93.75) );
	H2U_ASSERT( idtt::Near(deep.blocks.back().debt, 312.50) );
	H2U_ASSERT( idtt::Near(long_one.blocks.front().score, -300.00) );
	H2U_ASSERT( idtt::Near(long_one.blocks.front().debt, 480000.00) );
}
//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$//--//--//--//--//-$

H2U_HOW2USE_TESTS(idtt::Test_, Block_Score,){
	::Spec_table,
	::Zero_area,
	::Custom_params,
	::Measured_shapes
};
