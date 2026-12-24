# Quality metrics beyond SonarCloud

`ub-mode.sh` runs three of Robert C. Martin's tools on `src/`:
[mutator](https://github.com/unclebob/mutator),
[dryer](https://github.com/unclebob/dryer) and
[crapper](https://github.com/unclebob/crapper). Each answers a question
SonarCloud does not:

| Tool | What it reports | What SonarCloud shows instead |
| --- | --- | --- |
| mutator | Changes each covered operator, literal and condition, reruns the tests, and lists every change no test noticed | Coverage: whether a line ran, not whether a test checked what it did |
| dryer | Functions whose structure matches once local names and literals are set aside, from 4 lines | Copy-paste duplication from about 10 lines |
| crapper | CRAP per function: complexity weighed by the coverage of that function | Complexity and coverage as separate numbers |

None of them is a required check. The `Quality metrics` workflow runs them
every night, on demand (Actions, Quality metrics, Run workflow) and on a pull
request that changes this directory or the workflow, and puts the surviving
mutants, the worst CRAP scores and the duplicates in the run's summary. Every
report is in the run's `ub-mode` artifact.

Mutation testing takes most of the run, because every mutant runs the whole
suite: about 17 seconds on a 4-core runner, for a few thousand mutants. So a
run stops mutating after 100 minutes (20 on a pull request) and keeps what it
measured in `.metrics/mutate`, which the next run restores from the Actions
cache. Each run first reruns the mutants that survived and the ones in
functions whose text changed, then carries on with those never run. The first
pass takes a few nights; after that a night covers what changed.

A mutant can turn a loop into one that never ends and keeps what it reads. Each
test worker therefore stops at 512 MB, and the mutant counts as killed. Without
that limit, a few such mutants at once take all the memory of the runner, which
GitHub then shuts down before the results are saved.

## Running it locally

```sh
scripts/quality/ub-mode.sh                    # coverage, crap, dry, mutate
scripts/quality/ub-mode.sh coverage mutate    # some steps only
scripts/quality/ub-mode.sh summary            # the Markdown the workflow prints
UB_MODE_MUTATE_MINUTES=30 scripts/quality/ub-mode.sh mutate   # stop mutating after 30 minutes
UB_MODE_MUTATE_ALL=1 scripts/quality/ub-mode.sh mutate        # rerun every mutant, killed ones too
```

The first run clones the three tools, at the commits the script pins, into
`.cache/ub-mode` and installs each in its own virtualenv. They need Python 3.11
or newer: point `UB_MODE_PYTHON` at one if `python3` is older. `UB_MODE_HOME`
uses tools already cloned elsewhere. `tree-sitter-language-pack` stays below
2.0, which removed the `download` function the tools import.

Reports go to `.metrics/ub-mode`: `mutate.txt`, `crap.txt` and `dry.txt`. A
mutant runs the whole vitest suite because the test that covers a file is not
always next to it, nor always found by `vitest related`: a command loaded
through a dynamic import is not.

## Reading the results

A surviving mutant is a change to the code that every test still passes. Most
are a missing assertion: write the test that fails on it. A few are
equivalent, such as `>` to `>=` where the two values can never be equal; leave
those.

A duplicate is worth removing when the copies must change together, like the
same parser in four files. Two functions that only share a shape are not.
