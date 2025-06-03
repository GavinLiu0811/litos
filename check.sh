#!/bin/bash

# 源码路径（可修改为你的项目路径）
KERNEL_SRC_DIR="./litos"
APP_SRC_DIR="./applications"

# 生成结果输出目录
REPORT_DIR="./cppcheck-report"

# 创建目录
mkdir -p $REPORT_DIR

echo "🔍 正在运行 MISRA-C 静态分析..."

# 执行 Cppcheck MISRA 检查（注意 suppress 参数可定制）
cppcheck \
  --enable=all \
  --inconclusive \
  --std=c99 \
  --force \
  --inline-suppr \
  --quiet \
  --template=gcc \
  --xml \
  --xml-version=2 \
  "$KERNEL_SRC_DIR" 2> "$REPORT_DIR/kernel_cppcheck.xml"

cppcheck \
  --enable=all \
  --inconclusive \
  --std=c99 \
  --force \
  --inline-suppr \
  --quiet \
  --template=gcc \
  --xml \
  --xml-version=2 \
  "$APP_SRC_DIR" 2> "$REPORT_DIR/app_cppcheck.xml"



# 如果有 htmlreport.py（Cppcheck 附带），生成 HTML 报告
if command -v cppcheck-htmlreport &> /dev/null; then
    echo "📝 正在生成 KERNEL HTML 报告..."
    cppcheck-htmlreport \
      --file="$REPORT_DIR/kernel_cppcheck.xml" \
      --report-dir="$REPORT_DIR/kernel_html" \
      --source-dir="$KERNEL_SRC_DIR"
    echo "✅ 报告生成完成：$REPORT_DIR/kernel_html/index.html"
else
    echo "⚠️ 未安装 cppcheck-htmlreport，跳过HTML报告生成"
    echo "可使用以下命令安装："
    echo "  sudo pip install cppcheck-htmlreport"
fi

# 如果有 htmlreport.py（Cppcheck 附带），生成 HTML 报告
if command -v cppcheck-htmlreport &> /dev/null; then
    echo "📝 正在生成 HTML 报告..."
    cppcheck-htmlreport \
      --file="$REPORT_DIR/app_cppcheck.xml" \
      --report-dir="$REPORT_DIR/app_html" \
      --source-dir="$APP_SRC_DIR"
    echo "✅ 报告生成完成：$REPORT_DIR/app_html/index.html"
else
    echo "⚠️ 未安装 cppcheck-htmlreport，跳过HTML报告生成"
    echo "可使用以下命令安装："
    echo "  sudo pip install cppcheck-htmlreport"
fi


