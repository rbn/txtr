# Publish a txtr demo

The tag workflow builds the editor, exercises it in Chromium and keeps the static files as an artifact for seven days. Only the publish job uses the website credential.

## One-time setup

In txtr Settings → Environments, create **web**. Restrict deployments to **main** and tags matching **v*.*.***. Restrict release tag creation to trusted maintainers. Set **WEB_PUBLISH_TOKEN** in that environment to an expiring fine-grained GitHub token with access only to **rbn/richnyman.com** and **Contents** read/write. It can write elsewhere in that repository, so never store it in the project or print it in logs. A secret set in subosc is separate.

## Releases

Update web/README.md and merge into main first. From the updated checkout:

```sh
git switch main
git pull --ff-only
git tag -a v0.1.0 -m "First browser demo"
git push origin v0.1.0
```

Use a new semantic version for each release. The destination is public/txtr/0.1.0/ for this example. The website build adds navigation and the README. Check the separate Azure Static Web Apps run in richnyman.com before opening https://richnyman.com/txtr/0.1.0/.

To retry an existing tag, select Actions → Publish txtr demo → Run workflow from main. Keep dry_run checked for build and test only. Uncheck it to publish. Existing identical releases are skipped and differing releases are never overwritten. If only Azure failed, retry the website deployment instead.
