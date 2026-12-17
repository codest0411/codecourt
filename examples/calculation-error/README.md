# Example: Calculation Error (`BillingEngine::calculateTotal`)

This standalone C++20 example demonstrates a controlled calculation bug in `src/billing.cpp`:
`BillingEngine::calculateTotal()` performs integer division (`discount_percent / 100`), causing `BillingTest.DiscountRounding` to fail while `BillingTest.TaxRate` passes.

## Investigate with CODECOURT

```bash
codecourt init --project examples/calculation-error
codecourt investigate --project examples/calculation-error --test BillingTest.DiscountRounding
codecourt report --project examples/calculation-error --input CC-2026-00001 --format html --output report.html
```
