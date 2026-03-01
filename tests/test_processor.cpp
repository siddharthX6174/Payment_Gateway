#include <gtest/gtest.h>
#include "payment/processor.hpp"

using namespace payment;

// ============================================================================
// PROCESSOR TESTS
// ============================================================================

class ProcessorTest : public ::testing::Test {
protected:
    void SetUp() override {
        processor = std::make_shared<PaymentProcessor>();
        
        // Register test merchant
        Merchant merchant;
        merchant.merchant_id = "MERCHANT_001";
        merchant.name = "Test Store";
        merchant.api_key = "key_123";
        merchant.is_active = true;
        merchant.daily_limit = 100000 * 100;
        merchant.daily_processed = 0;
        
        processor->register_merchant(merchant);
    }

    std::shared_ptr<PaymentProcessor> processor;
};

TEST_F(ProcessorTest, ProcessorCreation) {
    EXPECT_TRUE(processor != nullptr);
}

TEST_F(ProcessorTest, MerchantRegistration) {
    EXPECT_TRUE(processor->is_merchant_active("MERCHANT_001"));
}

TEST_F(ProcessorTest, TransactionStorage) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    auto txn = std::make_shared<Transaction>("TXN_001", "MERCHANT_001", "CUST_001",
                                            card, 10000, Currency::USD, "Test");
    
    processor->store_transaction(txn);
    EXPECT_TRUE(processor->transaction_exists("TXN_001"));
    
    auto retrieved = processor->retrieve_transaction("TXN_001");
    EXPECT_EQ(retrieved->get_transaction_id(), "TXN_001");
}

TEST_F(ProcessorTest, PaymentValidation) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    auto txn = std::make_shared<Transaction>("TXN_001", "MERCHANT_001", "CUST_001",
                                            card, 10000, Currency::USD, "Test");
    
    EXPECT_TRUE(processor->validate_transaction(txn));
    EXPECT_TRUE(processor->validate_card(card));
}

TEST_F(ProcessorTest, InvalidTransaction) {
    auto invalid_txn = std::make_shared<Transaction>("TXN_001", "MERCHANT_001", "CUST_001",
                                                    nullptr, -1000, Currency::USD, "Test");
    
    EXPECT_FALSE(processor->validate_transaction(invalid_txn));
}

TEST_F(ProcessorTest, DailyLimitCheck) {
    Merchant merchant;
    merchant.merchant_id = "MERCHANT_001";
    merchant.daily_limit = 10000;
    merchant.daily_processed = 5000;
    
    EXPECT_TRUE(processor->check_daily_limit(merchant, 4000));
    EXPECT_FALSE(processor->check_daily_limit(merchant, 6000));
}

TEST_F(ProcessorTest, TransactionRetrieval) {
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    auto txn = std::make_shared<Transaction>("TXN_002", "MERCHANT_001", "CUST_001",
                                            card, 20000, Currency::USD, "Test");
    
    processor->store_transaction(txn);
    auto retrieved = processor->retrieve_transaction("TXN_002");
    
    EXPECT_NE(retrieved, nullptr);
    EXPECT_EQ(retrieved->get_amount(), 20000);
}

TEST_F(ProcessorTest, NonexistentTransaction) {
    auto retrieved = processor->retrieve_transaction("NONEXISTENT");
    EXPECT_EQ(retrieved, nullptr);
}
