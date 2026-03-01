#include <gtest/gtest.h>
#include "payment/transaction.hpp"

using namespace payment;

// ============================================================================
// TRANSACTION TESTS
// ============================================================================

TEST(TransactionTest, TransactionCreation) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    Transaction txn("TXN_001", "MERCHANT_001", "CUST_001", card, 10000, Currency::USD, "Test");
    
    EXPECT_EQ(txn.get_transaction_id(), "TXN_001");
    EXPECT_EQ(txn.get_merchant_id(), "MERCHANT_001");
    EXPECT_EQ(txn.get_customer_id(), "CUST_001");
    EXPECT_EQ(txn.get_amount(), 10000);
    EXPECT_EQ(txn.get_currency(), Currency::USD);
}

TEST(TransactionTest, TransactionStatusFlow) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    Transaction txn("TXN_001", "MERCHANT_001", "CUST_001", card, 10000, Currency::USD, "Test");
    
    EXPECT_EQ(txn.get_status(), TransactionStatus::PENDING);
    
    txn.set_status(TransactionStatus::AUTHORIZED);
    EXPECT_EQ(txn.get_status(), TransactionStatus::AUTHORIZED);
    EXPECT_TRUE(txn.is_authorized());
    
    txn.set_status(TransactionStatus::CAPTURED);
    EXPECT_EQ(txn.get_status(), TransactionStatus::CAPTURED);
    EXPECT_TRUE(txn.is_captured());
}

TEST(TransactionTest, RefundManagement) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    Transaction txn("TXN_001", "MERCHANT_001", "CUST_001", card, 10000, Currency::USD, "Test");
    
    txn.set_status(TransactionStatus::CAPTURED);
    EXPECT_TRUE(txn.is_refundable());
    
    txn.add_refund("REF_001", 5000);
    EXPECT_EQ(txn.get_total_refunded(), 5000);
    EXPECT_EQ(txn.get_remaining_amount(), 5000);
    
    txn.add_refund("REF_002", 5000);
    EXPECT_EQ(txn.get_total_refunded(), 10000);
    EXPECT_EQ(txn.get_remaining_amount(), 0);
}

TEST(TransactionTest, ExcessiveRefundRejection) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    Transaction txn("TXN_001", "MERCHANT_001", "CUST_001", card, 10000, Currency::USD, "Test");
    
    txn.set_status(TransactionStatus::CAPTURED);
    
    // Try to refund more than transaction amount
    txn.add_refund("REF_001", 15000);
    EXPECT_EQ(txn.get_total_refunded(), 0);  // Should be rejected
}

TEST(TransactionTest, TransactionMetadata) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    Transaction txn("TXN_001", "MERCHANT_001", "CUST_001", card, 10000, Currency::USD, "Test");
    
    txn.add_metadata("ip_address", "192.168.1.1");
    txn.add_metadata("user_agent", "Mozilla/5.0");
    
    auto metadata = txn.get_metadata();
    EXPECT_EQ(metadata["ip_address"], "192.168.1.1");
    EXPECT_EQ(metadata["user_agent"], "Mozilla/5.0");
}

TEST(TransactionTest, FailedTransactionNotRefundable) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    Transaction txn("TXN_001", "MERCHANT_001", "CUST_001", card, 10000, Currency::USD, "Test");
    
    txn.set_status(TransactionStatus::DECLINED);
    EXPECT_FALSE(txn.is_refundable());
    EXPECT_TRUE(txn.is_failed());
}
