# ECT 307 Waveguide Analyser Web GUI

The web GUI implements the rectangular waveguide calculations in
`../waveguide.cpp`. The site runs entirely in the browser and models an
air-filled guide with perfectly conducting walls.

- Enter the guide dimensions, operating frequency, and maximum mode indices.
- View valid TE and TM modes in cutoff order, including propagation status,
  phase constant, phase and group velocities, and TE/TM wave impedances.
- Review the dominant modes, first five modes, tied or nearly tied cutoff
  groups, and the highest phase velocity and lowest group velocity.
- Search by exact mode name (case insensitive), cutoff below a frequency,
  cutoff in an inclusive range, or propagating modes at a new frequency.
  The new-frequency search leaves the main analysis at its original frequency.
- The latest valid configuration, view and active search are restored with
  browser local storage. They are specific to the browser profile and site
  address.

## Vercel

Import `ayutismm/mw-project` and set **Root Directory** to `web`.
Use the **Other** framework preset. The committed `vercel.json` serves
`public/` directly. No install command, build step, account on the app, or
environment variables are required.

## Local preview

From the root of the repository:

```sh
python3 -m http.server 8000 --directory web/public
```

Open <http://localhost:8000>.
