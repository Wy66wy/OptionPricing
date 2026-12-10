// PerpetualAmericanOption.cpp
//
// Implementation of the perpetual American option.

#include "PerpetualAmericanOption.hpp"

#include <cmath>
#include <sstream>

// Constructors and destructor

PerpetualAmericanOption::PerpetualAmericanOption() : Option()
{
    Validate();
}

PerpetualAmericanOption::PerpetualAmericanOption(const OptionData& data)
    : Option(data)
{
    Validate();
}

PerpetualAmericanOption::PerpetualAmericanOption(
    const PerpetualAmericanOption& source)
    : Option(source)
{
}

PerpetualAmericanOption::~PerpetualAmericanOption()
{
}

PerpetualAmericanOption& PerpetualAmericanOption::operator=(
    const PerpetualAmericanOption& source)
{
    if (this == &source)
    {
        return *this;
    }

    Option::operator=(source);

    return *this;
}

void PerpetualAmericanOption::Validate() const
{
    Option::Validate();

    if (R() <= 0.0)
    {
        throw InvalidParameterException("r", R(),
            "a perpetual option needs a positive interest rate");
    }
}

std::unique_ptr<Option> PerpetualAmericanOption::Clone() const
{
    return std::unique_ptr<Option>(new PerpetualAmericanOption(*this));
}

// The exponents.
//
// y1 = 1/2 - b/sig^2 + sqrt((b/sig^2 - 1/2)^2 + 2r/sig^2)
// y2 = 1/2 - b/sig^2 - sqrt( same )
//
// The shared part is written once in each rather than factored into a
// third function: these are two lines of arithmetic and a helper would
// hide more than it saved.

double PerpetualAmericanOption::Y1() const
{
    double sig2 = Sigma() * Sigma();

    double fac = B() / sig2 - 0.5;
    fac *= fac;

    return 0.5 - B() / sig2 + std::sqrt(fac + 2.0 * R() / sig2);
}

double PerpetualAmericanOption::Y2() const
{
    double sig2 = Sigma() * Sigma();

    double fac = B() / sig2 - 0.5;
    fac *= fac;

    return 0.5 - B() / sig2 - std::sqrt(fac + 2.0 * R() / sig2);
}

// Price
//
//        K     ( y1 - 1   S  ) ^ y1                 K     ( y2 - 1   S  ) ^ y2
//  C = ------- ( ------- --- )              P = --------- ( ------- --- )
//      y1 - 1  (   y1     K  )                   1 - y2   (   y2     K  )
//
// These formulae hold only on the side of the exercise boundary where it
// is better to wait. An American option may be exercised at once, and
// beyond the boundary that is the optimal policy, so there the value is
// simply the payoff:
//
//     call:  exercised once S >= S** = K y1 / (y1 - 1), worth S - K
//     put:   exercised once S <= S*  = K y2 / (y2 - 1), worth K - S
//
// Applied beyond its boundary the formula has no meaning, and its values
// show it: below S* the put formula grows without bound as S falls,
// although a put can never be worth more than K.
//
// The call needs one more case. With b >= r, holding the underlying costs
// nothing net, so the call is never exercised early: at b = r it is worth
// the underlying itself, and with b > r its value is unbounded. There
// y1 <= 1 and the formula breaks down, so these cases are handled first.
double PerpetualAmericanOption::Price() const
{
    if (Type() == OptionType::Call)
    {
        if (B() > R())
        {
            throw InvalidParameterException("b", B(),
                "a perpetual call has no finite value when b > r");
        }

        if (B() == R())
        {
            return S();
        }

        double y1 = Y1();
        double boundary = K() * y1 / (y1 - 1.0);

        if (S() >= boundary)
        {
            return S() - K();
        }

        double factor = ((y1 - 1.0) * S()) / (y1 * K());

        return K() * std::pow(factor, y1) / (y1 - 1.0);
    }

    // y2 < 0 whenever r > 0, which Validate() guarantees, so neither
    // denominator below can vanish.
    double y2 = Y2();
    double boundary = K() * y2 / (y2 - 1.0);

    if (S() <= boundary)
    {
        return K() - S();
    }

    double factor = ((y2 - 1.0) * S()) / (y2 * K());

    return K() * std::pow(factor, y2) / (1.0 - y2);
}

std::string PerpetualAmericanOption::ToString() const
{
    std::stringstream ss;
    ss << "Perpetual American option [" << Option::ToString()
        << "] (T is not used)";
    return ss.str();
}
