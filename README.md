# Page replacement policies

Build on x86-64 Linux with `make`.

```sh
./vmtrace -p lru -n 30 ls -l -a
```

Use `-p fifo|lru|clock|lfu` to choose a policy and `-n` to set the number of pages (default 10). Use `-v` for every instruction or `-q` for the summary. Without either flag, the tracer prints page changes.

See [the report](experiments/page-replacement-report.pdf) for the results.
