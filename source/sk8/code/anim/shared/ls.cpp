// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim linear systems: NMatrix determinants and solving for blend coefficients by Cramer's rule.

#include "ls.h"

namespace Anim {

/**
  \brief Laplace expansion of the determinant of the minor made of the rows from level on and the
         columns still enabled in cols.
  \param cols   One coordinate per column: 1 while the column is in the minor, 0 once it is used.
  \param level  The row to expand along.
  \return       The minor's determinant.
*/
// 0x8283FAB8
float NMatrix::DeterminantRecursion(NVector &cols, unsigned int level) const
{
    float det = 0.0f;
    if (level + 1 == mNbCoords)
    {
        // Last row: one column is left.
        for (unsigned int i = 0; i < mNbCoords; i++)
        {
            if (cols[i] != 0.0f)
                det = GetVector(i)[level];
        }
    }
    else
    {
        // Each enabled column in turn, with alternating signs, times the minor without it.
        float sign = 1.0f;
        for (unsigned int i = 0; i < mNbCoords; i++)
        {
            if (cols[i] != 0.0f)
            {
                cols[i] = 0.0f;
                const float *column = GetVector(i);
                det += DeterminantRecursion(cols, level + 1) * column[level] * sign;
                cols[i] = 1.0f;
                sign *= -1.0f;
            }
        }
    }
    return det;
}

/**
  \brief The determinant of the matrix.
  \param vs  Stack for the temporary column flags.
  \return    The determinant.
*/
// 0x82847DA8
float NMatrix::Determinant(NVectorStack &vs) const
{
    NVector *cols = vs.PushNVector(mNbCoords);
    for (unsigned int i = 0; i < mNbCoords; i++)
        (*cols)[i] = 1.0f;

    float det = DeterminantRecursion(*cols, 0);
    vs.PopNVector(mNbCoords);
    return det;
}

/**
  \brief Solves the system for sVec by Cramer's rule (asserts that the solution's coordinates sum up to 1, as
         blend coefficients do).
  \param vs           Stack for the temporaries.
  \param determinant  The matrix's determinant (Determinant), not 0.
  \param cVec         The right-hand side.
  \param sVec         Receives the solution.
  \return             Whether no coordinate of the solution is negative (beyond -0.00001).
*/
// 0x82847E98
bool NMatrix::Solve(NVectorStack &vs, float determinant, const NVector &cVec, NVector &sVec) const
{
    float sum = 0.0f;
    bool noneNegative = true;
    NVector *savedColumn = vs.PushNVector(mNbCoords);

    // Coordinate i: the determinant with column i replaced by cVec, over the matrix's. The column is replaced
    // in place and restored afterwards.
    for (unsigned int i = 0; i < mNbCoords; i++)
    {
        float *column = const_cast<float *>(&mCoords[mNbCoords * i]);
        savedColumn->Set(column);
        cVec.CopyTo(column);
        float columnDet = Determinant(vs);
        savedColumn->CopyTo(column);
        float coef = columnDet / determinant;

        sVec[i] = coef;
        sum += coef;
        if (coef < -0.00001f)
            noneNegative = false;
    }

#line 95
    XCORE_ASSERT_MSG(sum > 0.98f && sum < 1.02f, "NMatrix Solve: the coefficients don't sum up to 1");
    vs.PopNVector(mNbCoords);
    return noneNegative;
}

} // namespace Anim
