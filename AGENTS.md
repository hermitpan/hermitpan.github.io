# Hermit Pan 博客维护指南

本指南适用于仓库根目录及其子目录。本站使用 Hugo 构建，内容围绕嵌入式系统与新能源。GitHub Pages 由 `origin/main` 部署，线上地址为 `https://hermitpan.github.io/`。

## 博客结构

| 路径 | 用途 |
| --- | --- |
| `hugo.toml` | 站点地址、菜单、分页、目录层级和文章固定链接 |
| `content/posts/` | 五个知识系列及其文章 |
| `content/categories/`、`content/tags/` | 分类和标签页面的名称、简介与顺序 |
| `layouts/index.html` | 首页标题、寄语、知识地图和文章入口 |
| `layouts/_default/`、`layouts/partials/docs/` | 列表和阅读页模板、左侧系列导航、分类与搜索，以及右侧本文目录 |
| `layouts/shortcodes/image.html` | 从当前文章目录读取配图的短代码 |
| `static/css/main.css`、`static/js/docs-nav.js` | 站点样式、侧栏折叠和文章搜索 |
| `.github/workflows/hugo.yaml` | 定义 Hugo 版本及 GitHub Pages 构建部署 |

## 新增文章

| 系列 | `content/posts/` 下的目录 |
| --- | --- |
| 嵌入式系统体系 | `embedded-systems/` |
| 新能源体系 | `new-energy/` |
| 编译环境及语言系列 | `build-and-languages/` |
| 测试工具系列 | `test-tools/` |
| 生活杂感系列 | `life-notes/` |

- 系列的 `_index.md` 定义名称、简介和顺序。每篇文章在系列下单独建目录，正文用 `index.md`，配图放在同级 `images/`，其他附件也随文存放。
- 参考邻近文章填写 `title`、`date`、`draft`、`slug`、`weight`、`description`、`summary`、`categories`、`tags` 和 `toc`。`weight` 控制排序，目录归属决定系列，`categories` 支持跨系列分类。
- 正文用二级标题划分主要章节，设 `toc: true` 显示本文目录。用 `{{< image src="overview.svg" alt="图示说明" caption="图注" >}}` 插入配图。
- 文章的公开地址为 `/posts/<slug>/`。新增文章使用唯一的 `slug`，移动已发布文章时保留其 `slug` 并检查站内链接。准备发布时确认 `draft: false` 且发布时间已到。

## 本地预览与验证

在仓库根目录运行以下命令。Hugo 版本以 `.github/workflows/hugo.yaml` 中的 `HUGO_VERSION` 为准。

```powershell
hugo server -D
```

在 `http://localhost:1313/` 检查文章渲染、图片和附件、目录锚点及侧栏跳转。正式发布前运行生产构建，确认文章出现在相应系列和分类中。

```powershell
hugo --gc --minify
```

Git 提交博客源码和随文附件。`public/` 是构建输出，由 GitHub Actions 上传发布，已在 `.gitignore` 中排除。

## 推送与自动部署

1. 收到发布请求时，用 `git remote get-url --push origin` 核对远程为 `https://github.com/hermitpan/hermitpan.github.io.git`。运行 `git fetch origin` 后用 `git status --short --branch` 检查修改范围和 `main` 的同步状态。远程有新提交时，先合并远程改动并重新验证，再推送。
2. 本地构建通过后，只暂存本次发布的文件。下面以发布新能源系列为例，其他变更用实际文件路径替换 `git add` 的路径。

   ```powershell
   git add -- content/posts/new-energy/
   git diff --cached --check
   git diff --cached --stat
   git commit -m "更新新能源专题文章"
   git push origin main
   ```

3. GitHub 仓库的 **Settings → Pages → Build and deployment → Source** 使用 **GitHub Actions**。推送 `main` 后，`Build and deploy` 自动运行 Hugo、上传 `public/` 并部署到 Pages。已推送的版本需要重新部署时，可在 **Actions → Build and deploy → Run workflow** 手动运行。
4. 在 **Actions** 中确认本次提交的 `build` 和 `deploy` 均成功，再打开线上文章确认正文、配图和跳转。工作流失败时查看对应步骤日志。部署成功但浏览器仍显示旧内容时，用 `Ctrl+F5` 刷新后核对。
