# evidence / 证据文件说明

- `dual_imu_sd_pass.png`：用户上传的该次真实串口输出截图，显示程序报告双 IMU + SD 测试通过。仅为截图，不代表每行 CSV 已被固件验证。
- `dual_imu_test.csv`：用户从真实 MicroSD 导出的原始文件，原样复制，未改写任何数据。
- `data_analysis.md`：依据上面的原始 CSV 计算的表格统计和结论边界。
- `acceleration_norm.png`、`angular_rate_norm.png`：依据原始 CSV 绘制的分析图，**不是原始采集证据**。

注意：原始 IMU 为悬挂且未固定状态；用户不确定采集过程中是否发生过扰动。不能将其作为标准静态标定数据。
