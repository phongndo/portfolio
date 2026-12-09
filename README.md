# portfolio

```sh
nix develop
just setup
just watch
```

```sh
just fmt
just check
```

The site's Cloudflare infrastructure is declared in `alchemy.run.ts` with
[Alchemy](https://alchemy.run). Pushes to `main` deploy it; to deploy by hand:

```sh
bun alchemy profile edit --add Cloudflare  # once
just plan
just deploy
```

## License

Copyright © 2026 Phong N Do. All rights reserved. See [LICENSE](LICENSE).
