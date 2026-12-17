#pragma once

namespace billing {

class BillingEngine {
public:
    /// @brief Applies tax rate to a subtotal.
    [[nodiscard]] static double applyTax(double amount, double tax_rate_percent);

    /// @brief Calculates total after percentage discount.
    [[nodiscard]] static double calculateTotal(double subtotal, int discount_percent);
};

}  // namespace billing
