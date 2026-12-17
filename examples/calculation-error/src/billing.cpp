#include "billing.hpp"

namespace billing {

double BillingEngine::applyTax(double amount, double tax_rate_percent) {
    return amount * (1.0 + (tax_rate_percent / 100.0));
}

double BillingEngine::calculateTotal(double subtotal, int discount_percent) {
    // Controlled calculation bug: integer division (discount_percent / 100) truncates to 0
    // for any discount_percent < 100, and implicit int cast drops cents.
    const double factor = static_cast<double>(discount_percent / 100);
    return subtotal * (1.0 - factor);
}

}  // namespace billing
