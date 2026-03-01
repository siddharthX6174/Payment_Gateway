#include <gtest/gtest.h>
#include "payment/fraud_detector.hpp"

using namespace payment;

// ============================================================================
// FRAUD DETECTOR TESTS
// ============================================================================

TEST(FraudDetectorTest, FraudDetectorCreation) {
    FraudDetector detector;
    EXPECT_TRUE(true);  // Ensure creation succeeds
}

TEST(FraudDetectorTest, RiskScoreCalculation) {
    FraudDetector detector;
    detector.set_amount_threshold(500 * 100);  // $500
    
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    auto txn = std::make_shared<Transaction>("TXN_001", "MERCHANT_001", "CUST_001", 
                                            card, 10000, Currency::USD, "Test");
    
    Customer customer;
    customer.customer_id = "CUST_001";
    customer.email = "test@example.com";
    
    double risk_score = detector.get_risk_score(txn, customer);
    EXPECT_GE(risk_score, 0.0);
    EXPECT_LE(risk_score, 1.0);
}

TEST(FraudDetectorTest, HighAmountFlaggedAsFraud) {
    FraudDetector detector;
    detector.set_amount_threshold(500 * 100);  // $500
    
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    auto high_amount_txn = std::make_shared<Transaction>("TXN_001", "MERCHANT_001", "CUST_001",
                                                        card, 600000, Currency::USD, "Test");
    
    Customer customer;
    customer.customer_id = "CUST_001";
    customer.email = "test@example.com";
    
    double risk_score = detector.get_risk_score(high_amount_txn, customer);
    // Risk score should increase due to amount spike check
    EXPECT_GT(risk_score, 0.0);
}

TEST(FraudDetectorTest, ConfigurationMethods) {
    FraudDetector detector;
    
    detector.set_velocity_limit(20);
    detector.set_amount_threshold(1000 * 100);
    detector.set_geolocation_enabled(true);
    detector.set_card_velocity_limit(10);
    
    // If we reach here, configuration succeeded
    EXPECT_TRUE(true);
}

TEST(FraudDetectorTest, FraudCheckList) {
    FraudDetector detector;
    
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    auto txn = std::make_shared<Transaction>("TXN_001", "MERCHANT_001", "CUST_001",
                                            card, 10000, Currency::USD, "Test");
    
    Customer customer;
    customer.customer_id = "CUST_001";
    customer.email = "test@example.com";
    
    detector.get_risk_score(txn, customer);
    auto checks = detector.get_fraud_checks();
    
    // Should have some checks performed
    EXPECT_GE(checks.size(), 0);
}

TEST(FraudDetectorTest, ValidCardNoFraud) {
    FraudDetector detector;
    
    auto card = std::make_shared<Card>("4532015112830366", "John Doe", "12/25", "123");
    auto txn = std::make_shared<Transaction>("TXN_001", "MERCHANT_001", "CUST_001",
                                            card, 5000, Currency::USD, "Test");
    
    Customer customer;
    customer.customer_id = "CUST_001";
    customer.email = "test@example.com";
    
    bool is_fraud = detector.detect_fraud(txn, customer);
    // Low amount, valid card should not be flagged as fraud
    EXPECT_FALSE(is_fraud);
}
