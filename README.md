# Hermit Pan 博客

基于 Hugo 的静态博客。推送到 main 分支后，GitHub Actions 会自动构建并发布到 GitHub Pages。

## 本地预览

安装 Hugo 后，在仓库目录运行：hugo server -D

正式构建：hugo --gc --minify

## 写文章

每篇文章在 `content/posts/` 下有自己的目录。正文写在 `index.md`，配图放在同目录的 `images/`，其他附件可按用途放在文章目录内。

```text
content/posts/文章目录/
  index.md
  images/
    overview.svg
```

在正文中用 `{{< image src="overview.svg" alt="示意图说明" caption="图注" >}}` 引用配图。修改标题、日期和摘要后，将 `draft` 设为 `false` 即可发布。保留已发布文章的 `slug` 可维持原有链接。

## GitHub Pages

进入仓库 Settings → Pages，将 Build and deployment → Source 设为 GitHub Actions。之后推送到 main 分支即可自动部署；也可以在 Actions 页面手动运行 Build and deploy。

站点地址：https://hermitpan.github.io/
