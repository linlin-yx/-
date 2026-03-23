#!/usr/bin/env bash
set -e

# ===== 选择模式：1=mock不真实发短信；0=真实发短信 =====
export MOCK_SMS=0

# ===== 真实发短信时必须设置 =====
export IHUYI_ACCOUNT="C59437906"
export IHUYI_PASSWORD="854917e6204becbb65a0584cd67499d1"

# ===== 开发建议：频控和固定验证码 =====
export SMS_MIN_INTERVAL_SEC=10
export SMS_EXPIRE_SEC=300
export SMS_FIXED_CODE=123456
