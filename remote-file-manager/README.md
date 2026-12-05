# YOKO Remote File Manager

Mobile-first private file manager built for Vercel.

- Node.js API: authenticated R2 list, presigned upload/download, delete.
- Python API: authenticated Python runtime health endpoint.
- Cloudflare R2: persistent object storage.
- Uploads go directly from the browser to R2 with short-lived presigned URLs; they do not pass through Vercel's 4.5 MB function body limit.

## Required Vercel environment variables

- `FM_ADMIN_PASSWORD`
- `FM_SESSION_SECRET`
- `R2_ACCOUNT_ID`
- `R2_ACCESS_KEY_ID`
- `R2_SECRET_ACCESS_KEY`
- `R2_BUCKET_NAME`

R2 credentials must be generated in Cloudflare after enabling R2. Do not commit credentials to GitHub.

## Setup note

Configure bucket CORS to allow the deployed Vercel origin for PUT/GET/HEAD and the Content-Type header. Use private bucket access; the app relies on expiring signed URLs.
