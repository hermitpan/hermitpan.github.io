# Hermit Pan 博客

基于 Hugo 的静态博客。推送到 main 分支后，GitHub Actions 会自动构建并发布到 GitHub Pages。

## 本地预览

安装 Hugo 后，在仓库目录运行：hugo server -D

正式构建：hugo --gc --minify

## 写文章

在 `content/posts/` 下先选系列，再为每篇文章建立独立目录。正文写在 `index.md`，配图放在同目录的 `images/`，其他附件也随文章存放。

```text
content/posts/
  embedded-systems/
    _index.md
    文章目录/
      index.md
      images/
        overview.svg
```

在正文中用 `{{< image src="overview.svg" alt="示意图说明" caption="图注" >}}` 引用配图。修改标题、日期和摘要后，将 `draft` 设为 `false` 即可发布。保留已发布文章的 `slug` 可维持原有链接。

| 系列 | `content/posts/` 下的目录 |
| --- | --- |
| 嵌入式系统体系 | `embedded-systems/` |
| 新能源体系 | `new-energy/` |
| 编译环境及语言系列 | `build-and-languages/` |
| 测试工具系列 | `test-tools/` |
| DIY项目集合 | `life-notes/` |

系列的 `_index.md` 定义名称、简介和顺序。文章所在目录决定其系列，可在阅读页左侧的「知识系列」切换文章，右侧的「本文目录」用于跳转章节。文章的 `categories` 可填写多个分类，例如 `categories: ["嵌入式系统", "Linux", "MCU"]`。侧栏搜索匹配标题、摘要、系列、分类和 `tags` 标签。

## GitHub Pages

进入仓库 Settings → Pages，将 Build and deployment → Source 设为 GitHub Actions。之后推送到 main 分支即可自动部署；也可以在 Actions 页面手动运行 Build and deploy。

站点地址：https://hermitpan.github.io/
