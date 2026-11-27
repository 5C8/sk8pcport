// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Coefficient tables of Lion's quick trigonometry functions (qtrig).
/// The Lion library shipped without debug information, so the file was rebuilt from the binary: the
/// linker map puts only these ten data symbols in Lion:qtrig.obj (no functions; the qtrig functions are
/// inline, ext-include/maths/c/qtrig_c.inl). Values from their .data copies (0x8448CDF0..0x8448CF2F),
/// in address order; the table sizes come from the gaps between the symbols.

#include "ext-include/maths/qtrig.h"

// The tables are cVector arrays with no dynamic initializer in the binary. cVector has constructors, so
// it cannot be brace-initialized as an aggregate; with the constructors' inline bodies the optimizing
// compiler (/O1 and up) runs these constructor calls at compile time and emits initialized .data (an
// unoptimized /Od build would keep a dynamic initializer).

/// Constants of the arctangent: the rational approximation's coefficients (1, 0.43157974, 0.76443946,
/// 0.05831938), then -pi/2, pi/2 and pi (.data 0x8448CDF0, 7 floats).
float gQtrigAtanMults2[7] = {
    1.0f, 0.43157974f, 0.76443946f, 0.05831938f, -1.5707964f, 1.5707964f, 3.1415927f,
};

/// Coefficients of the cosine's Taylor series, (-1)^n / (2n)! for n = 1..8, four per vector; read
/// by qcosf (0x831DF368), the Lion library's quick cosine (.data 0x8448CE0C; the value for n = 7 is
/// one ulp off the correctly rounded -1/14!, as in the binary).
cVector gQtrigCosMults[2] = {
    cVector(-0.5f, 0.0416666679f, -0.00138888892f, 2.48015876e-05f),
    cVector(-2.755732e-07f, 2.08767559e-09f, -1.14707462e-11f, 4.77947726e-14f),
};

/// The cosine coefficients of gQtrigCosMults, each one twice (two cosines evaluated at once; .data
/// 0x8448CE30).
cVector gQtrigCos2Mults[4] = {
    cVector(-0.5f, -0.5f, 0.041666668f, 0.041666668f),
    cVector(-0.0013888889f, -0.0013888889f, 2.4801588e-05f, 2.4801588e-05f),
    cVector(-2.755732e-07f, -2.755732e-07f, 2.0876756e-09f, 2.0876756e-09f),
    cVector(-1.1470746e-11f, -1.1470746e-11f, 4.7794773e-14f, 4.7794773e-14f),
};

/// Constants of the combined sine and cosine (.data 0x8448CE70).
cVector gQtrigSinCosMults[2] = {
    cVector(1.0f, 1.0f, -2.0f, -2.0f),
    cVector(3.0f, 3.0f, 0.0f, 0.0f),
};

/// Coefficients of the sine's Taylor series, (-1)^n / (2n + 1)! for n = 1..8 (.data 0x8448CE90).
cVector gQtrigSinMults[2] = {
    cVector(-0.16666667f, 0.008333334f, -0.0001984127f, 2.7557319e-06f),
    cVector(-2.5052108e-08f, 1.6059044e-10f, -7.6471636e-13f, 2.8114574e-15f),
};

/// Coefficients of the tangent's Taylor series from x^3 on (1/3, 2/15, 17/315, ...; .data 0x8448CEB0).
cVector gQtrigTanMults[2] = {
    cVector(0.33333334f, 0.13333334f, 0.053968254f, 0.021869488f),
    cVector(0.008863236f, 0.003592128f, 0.0014558344f, 0.0005900275f),
};

/// Coefficients of the arctangent's Taylor series, (-1)^n / (2n + 1) for n = 1..8 (.data 0x8448CED0).
cVector gQtrigAtanMults[2] = {
    cVector(-0.33333334f, 0.2f, -0.14285715f, 0.11111111f),
    cVector(-0.09090909f, 0.07692308f, -0.06666667f, 0.05882353f),
};

/// Coefficients of the arcsine's Taylor series from x^3 on (1/6, 3/40, 15/336, ...; .data 0x8448CEF0).
cVector gQtrigAsinMults[2] = {
    cVector(0.16666667f, 0.075f, 0.04464286f, 0.030381944f),
    cVector(0.022372158f, 0.017352764f, 0.013964844f, 0.011551801f),
};

/// Angle constants: 1 / (2 pi), pi, 2 pi, pi / 2 (.data 0x8448CF10).
cVector gQtrigKevinPressman(0.15915494f, 3.1415927f, 6.2831855f, 1.5707964f);

/// Angle constants of the tangent: 1 / pi, pi / 2, pi, 0 (.data 0x8448CF20).
cVector gQtrigTanPies(0.31830987f, 1.5707964f, 3.1415927f, 0.0f);
