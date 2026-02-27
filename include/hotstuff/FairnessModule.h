#ifndef _HOTSTUFF_FAIRNESS_MODULE_H
#define _HOTSTUFF_FAIRNESS_MODULE_H

#include <vector>
#include <map>
#include <cmath>
#include <algorithm>
#include <unordered_map>
#include "hotstuff/type.h" //识别 uint256_t 和 ReplicaID

namespace hotstuff { 

    class FairnessEngine {
    public:
        // 配置参数
        struct Config {
            double alpha = 0.1;      // 缩放系数
            double beta = 1e-5;       // 手续费权重因子
            double lambda = 0.2;      // EWMA 平滑因子
            double rbo_p = 0.9;       // RBO 衰减参数
        };

        FairnessEngine(Config cfg) : config(cfg) {}

        //1. 动态计算权重因子 k = alpha^(1/N)
        double calculateK(int N) {
            if (N <= 0) return 0.5;
            return std::pow(config.alpha, 1.0 / N);
        }

        // 2. 计算本地权重 Wi = 1 - k^d + beta * fee
        double calculateLocalWeight(int d, double k, double fee) {
            return 1.0 - std::pow(k, (double)d) + (config.beta * fee);
        }

        // 3. 全局加权聚合 W_final = Σ (Ri * Wi)
        double aggregateGlobalWeight(const std::map<int, double>& node_weights,
            const std::map<int, double>& reputations);

        // 4. 计算 RBO 相似度 (用于信誉更新)
        // 注意：这里将 uint256 改为了 uint256_t
        double calculateRBO(const std::vector<uint256_t>& local_order,
            const std::vector<uint256_t>& global_order);

        // 5. EWMA 更新信誉分 Ri(t+1) = (1-λ)Ri(t) + λ*Si(t)
        void updateReputation(int node_id, double current_rbo_score);

        // 获取节点的当前信誉分
        double getReputation(int node_id) {
            // 使用 ReplicaID 对应的 int 类型作为索引
            if (reputation_table.find(node_id) == reputation_table.end()) return 1.0;
            return reputation_table[node_id];
        }

    private:
        Config config;
        // 存储节点的信誉分 Ri
        std::unordered_map<int, double> reputation_table;
    };

} // namespace hotstuff

#endif