#include "gtest/gtest.h"
#include <QGSettings>
#include "../registeredQDbus/sysdbusregister.h"



class HardwarePowerControlTest : public ::testing::Test {
protected:
    void SetUp() override {
        hwControl = new HardwarePowerControl();
    }
    void TearDown() override {
        delete hwControl;
    }

    HardwarePowerControl* hwControl{nullptr};
};

// GPU频率模式测试
TEST_F(HardwarePowerControlTest, GpuFrequencyTest) {
    // 测试有效值
    for(int policy = 0; policy <= 2; policy++) {
        EXPECT_NO_THROW(hwControl->setGpuFrequencyMode(policy));
    }
    
    // 测试无效值
    EXPECT_NO_THROW({
        hwControl->setGpuFrequencyMode(-1);
        hwControl->setGpuFrequencyMode(3);
    });
}

// 音频模式测试
TEST_F(HardwarePowerControlTest, AudioModeTest) {
    // 测试有效值
    for(int policy = 0; policy <= 2; policy++) {
        EXPECT_NO_THROW(hwControl->setAudioMode(policy));
    }
    
    // 测试无效值
    EXPECT_NO_THROW({
        hwControl->setAudioMode(-1);
        hwControl->setAudioMode(3);
    });
}

// PCIE ASPM模式测试
TEST_F(HardwarePowerControlTest, PcieAspmTest) {
    // 测试有效值
    for(int policy = 0; policy <= 2; policy++) {
        EXPECT_NO_THROW(hwControl->setPcieAspmMode(policy));
    }
    
    // 测试无效值
    EXPECT_NO_THROW({
        hwControl->setPcieAspmMode(-1);
        hwControl->setPcieAspmMode(3);
    });
}

class UpmCustomHardwareConfigTest : public ::testing::Test {
protected:
    void SetUp() override {
        config = UpmCustomHardwareConfig::self();
    }

    UpmCustomHardwareConfig* config{nullptr};
};

// 测试单例模式
TEST_F(UpmCustomHardwareConfigTest, SingletonTest) {
    EXPECT_NE(config, nullptr);
    EXPECT_EQ(config, UpmCustomHardwareConfig::self());
}

// 测试硬件识别
TEST_F(UpmCustomHardwareConfigTest, HardwareDetectionTest) {
    bool isPangu = config->isPanguM900();
    EXPECT_NO_THROW(isPangu);
}

// 测试扩展配置获取
TEST_F(UpmCustomHardwareConfigTest, ExtendConfigTest) {
    QString configKey = "test_key";
    QString configValue;
    
    bool result = config->getExtendConfig(configKey, configValue);
    EXPECT_NO_THROW(result);
    
    // 测试空键
    QString emptyKey;
    QString emptyValue;
    EXPECT_NO_THROW(config->getExtendConfig(emptyKey, emptyValue));
}

class SysDbusRegisterTest : public ::testing::Test {
protected:
    void SetUp() override {
        register_ = new SysdbusRegister();
    }

    void TearDown() override {
        delete register_;
    }

    SysdbusRegister* register_{nullptr};
};
// 用户管理测试
TEST_F(SysDbusRegisterTest, UserManagementTest) {
    QString testUser = "testUser";
    EXPECT_NO_THROW(register_->UserLogin(testUser));
    EXPECT_NO_THROW(register_->UserActive(testUser));
    EXPECT_NO_THROW(register_->UserLogout(testUser));
}

// 亮度控制测试
TEST_F(SysDbusRegisterTest, BrightnessControlTest) {
    EXPECT_NO_THROW({
        bool canSetBrightness = register_->CanSetBrightness();
        if (canSetBrightness) {
            int maxBrightness = register_->GetMaxBrightness();
            EXPECT_GT(maxBrightness, 0);

            int oldBrightness = register_->GetBrightnessPercent();
            register_->SetBrightnessPercent(50);
            EXPECT_EQ(register_->GetBrightnessPercent(), 50);
            register_->SetBrightnessPercent(oldBrightness);
        }
    });
    
    EXPECT_NO_THROW(register_->SetReduceBacklightSwitch(true));
}

// 电源策略测试
TEST_F(SysDbusRegisterTest, PowerPolicyTest) {
    int oldCpuPolicy = register_->GetCpuPolicy();
    
    EXPECT_NO_THROW({
        register_->SetPcPolicy(1);
        register_->SetCpuPolicy(1);
        register_->SetGpuPolicy(1);
        register_->SetAudioPolicy(1);
        register_->SetAspmPolicy(1);
    });
    
    EXPECT_EQ(register_->GetCpuPolicy(), 1);
    register_->SetCpuPolicy(oldCpuPolicy);
}

class UpmCpuControlTest : public ::testing::Test {
protected:
    void SetUp() override {
        cpuControl = new UpmCpuControl();
    }

    void TearDown() override {
        delete cpuControl;
    }

    UpmCpuControl* cpuControl{nullptr};
};

// CPU核心数量测试
TEST_F(UpmCpuControlTest, CpuCoreNumTest) {
    EXPECT_GT(cpuControl->getCpuCoreNum(), 0);
}

// CPU核心策略测试
TEST_F(UpmCpuControlTest, CpuCorePolicyTest) {
    int coreNum = cpuControl->getCpuCoreNum();
    for(int i = 0; i < coreNum; i++) {
        EXPECT_NO_THROW({
            cpuControl->setCorePolicy(i, 1);
            cpuControl->setCoreMaxFreq(i, 2000000);
            int defaultFreq = cpuControl->getDefaultCoreMaxFreq(i);
            EXPECT_GT(defaultFreq, 0);
            cpuControl->setCoreDefaultMaxFreq(i);
        });
    }
}

// 全局CPU策略测试
TEST_F(UpmCpuControlTest, AllCorePolicyTest) {
    EXPECT_NO_THROW({
        cpuControl->setAllCorePolicy(1);
        cpuControl->setAllCoreMaxFreq(2000000);
        cpuControl->setAllCoreDefaultMaxFreq();
    });
}

// CPU占用参数配置测试
TEST_F(UpmCpuControlTest, CpuOccupyConfigTest) {
    EXPECT_NO_THROW(cpuControl->configCpuOccupyParameter(
        1,      // cpuPolicy
        100,    // cpuSamplingInterval
        50,     // offlineCpuOccupy
        80,     // onlineCpuOccupy
        1       // reserveCoreNum
    ));
}

int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}