#include <gtest/gtest.h>
#include "payment/gateway.hpp"

using namespace payment;

// ============================================================================
// GATEWAY TESTS
// ============================================================================

class GatewayTest : public ::testing::Test {
protected:
    void SetUp() override {
        gateway = std::make_unique<PaymentGateway>();
        
        // Register test merchant
        Merchant merchant;
        merchant.merchant_id = "MERCHANT_001";
        merchant.name = "Test Store";
        merchant.api_key = "key_123456";
        merchant.is_active = true;
        merchant.daily_limit = 100000 * 100;
        merchant.daily_processed = 0;
        
        gateway->register_merchant(merchant);
    }

    std::unique_ptr<PaymentGateway> gateway;
};

TEST_F(GatewayTest, GatewayCreation) {
    EXPECT_TRUE(gateway != nullptr);
}

TEST_F(GatewayTest, MerchantAuthentication) {
    EXPECT_TRUE(gateway->authenticate_merchant("MERCHANT_001", "key_123456"));
    EXPECT_FALSE(gateway->authenticate_merchant("MERCHANT_001", "wrong_key"));
    EXPECT_FALSE(gateway->authenticate_merchant("NONEXISTENT", "key_123456"));
}

TEST_F(GatewayTest, ValidPaymentRequest) {
    PaymentRequest request;
    request.merchant_id = "MERCHANT_001";
    request.api_key = "key_123456";
    request.customer_id = "CUST_001";
    request.card_number = "4532015112830366";
    request.card_holder_name = "John Doe";
    request.expiry_date = "12/25";
    request.cvv = "123";
    request.amount = 10000;
    request.currency = Currency::USD;
    request.description = "Test Payment";
    request.customer.email = "test@example.com";
    
    PaymentResponse response = gateway->process_payment(request);
    
    EXPECT_TRUE(response.success);
    EXPECT_FALSE(response.transaction_id.empty());
}

TEST_F(GatewayTest, InvalidCardPayment) {
    PaymentRequest request;
    request.merchant_id = "MERCHANT_001";
    request.api_key = "key_123456";
    request.customer_id = "CUST_001";
    request.card_number = "1234567890123456";  // Invalid card
    request.card_holder_name = "John Doe";
    request.expiry_date = "12/25";
    request.cvv = "123";
    request.amount = 10000;
    request.currency = Currency::USD;
    request.customer.email = "test@example.com";
    
    PaymentResponse response = gateway->process_payment(request);
    
    EXPECT_FALSE(response.success);
}

TEST_F(GatewayTest, InvalidMerchantPayment) {
    PaymentRequest request;
    request.merchant_id = "INVALID_MERCHANT";
    request.api_key = "wrong_key";
    request.customer_id = "CUST_001";
    request.card_number = "4532015112830366";
    request.card_holder_name = "John Doe";
    request.expiry_date = "12/25";
    request.cvv = "123";
    request.amount = 10000;
    request.currency = Currency::USD;
    request.customer.email = "test@example.com";
    
    PaymentResponse response = gateway->process_payment(request);
    
    EXPECT_FALSE(response.success);
    EXPECT_EQ(response.response.code, ResponseCode::INVALID_MERCHANT_KEY);
}

TEST_F(GatewayTest, DebugModeToggle) {
    gateway->enable_debug_mode(true);
    gateway->enable_debug_mode(false);
    
    // If we reach here, toggle succeeded
    EXPECT_TRUE(true);
}

TEST_F(GatewayTest, TransactionStatusQuery) {
    // First process a payment
    PaymentRequest request;
    request.merchant_id = "MERCHANT_001";
    request.api_key = "key_123456";
    request.customer_id = "CUST_001";
    request.card_number = "4532015112830366";
    request.card_holder_name = "John Doe";
    request.expiry_date = "12/25";
    request.cvv = "123";
    request.amount = 10000;
    request.currency = Currency::USD;
    request.customer.email = "test@example.com";
    
    PaymentResponse payment_response = gateway->process_payment(request);
    
    if (payment_response.success) {
        // Query status
        PaymentResponse status_response = gateway->get_transaction_status(
            "MERCHANT_001",
            payment_response.transaction_id
        );
        
        EXPECT_TRUE(status_response.success);
        EXPECT_EQ(status_response.transaction_id, payment_response.transaction_id);
    }
}

TEST_F(GatewayTest, AuthorizeOnlyPayment) {
    PaymentRequest request;
    request.merchant_id = "MERCHANT_001";
    request.api_key = "key_123456";
    request.customer_id = "CUST_001";
    request.card_number = "4532015112830366";
    request.card_holder_name = "John Doe";
    request.expiry_date = "12/25";
    request.cvv = "123";
    request.amount = 10000;
    request.currency = Currency::USD;
    request.customer.email = "test@example.com";
    
    PaymentResponse auth_response = gateway->authorize_payment(request);
    
    EXPECT_TRUE(auth_response.success);
    EXPECT_EQ(auth_response.status, TransactionStatus::AUTHORIZED);
}

TEST_F(GatewayTest, RefundSuccessfulPayment) {
    // Process payment first
    PaymentRequest request;
    request.merchant_id = "MERCHANT_001";
    request.api_key = "key_123456";
    request.customer_id = "CUST_001";
    request.card_number = "4532015112830366";
    request.card_holder_name = "John Doe";
    request.expiry_date = "12/25";
    request.cvv = "123";
    request.amount = 10000;
    request.currency = Currency::USD;
    request.customer.email = "test@example.com";
    
    PaymentResponse payment_response = gateway->process_payment(request);
    
    if (payment_response.success) {
        // Refund the payment
        PaymentResponse refund_response = gateway->refund_payment(
            "MERCHANT_001",
            payment_response.transaction_id,
            5000
        );
        
        EXPECT_TRUE(refund_response.success);
    }
}
