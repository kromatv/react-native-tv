import { createHash } from 'node:crypto';
import { mkdirSync, realpathSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { parseArgs } from 'node:util';
import { loadAppProject } from '../src/app/app-project.ts';
import { cacheDir } from '../src/cache-dir.ts';
import { Reporter } from '../src/cli/reporter.ts';
import { PACKAGE_ROOT, RUNTIME_DIR } from '../src/package-paths.ts';
import { ensureCodegen } from '../src/runtime/build-runtime.ts';
import { buildCMakeProject, sourcesKey } from '../src/runtime/cmake.ts';
import { ensureHermesHostCompilers } from '../src/runtime/hermes-host.ts';
import { buildsDir } from '../src/simulator/paths.ts';
import { ccacheEnvironment, simulatorDefinitions } from '../src/simulator/simulator-build.ts';
import type { Task } from '../src/task.ts';
import { pathInside } from './path-inside.ts';
import { lcovToSonar } from './sonar-coverage.ts';

const TESTS = 'rn-webos-host-tests';
const RUNTIME = 'react-native-webos';

interface TestBuild {
  readonly dir: string;
  readonly definitions: Readonly<Record<string, string>>;
  readonly coverage: boolean;
}

async function compileTests(task: Task, build: TestBuild): Promise<void> {
  await buildCMakeProject(task, {
    source: RUNTIME_DIR,
    build: build.dir,
    definitions: {
      ...build.definitions,
      RN_WEBOS_TESTS: 'ON',
      RN_WEBOS_COVERAGE: build.coverage ? 'ON' : 'OFF',
    },
    targets: build.coverage ? [TESTS, RUNTIME] : [TESTS],
    env: ccacheEnvironment(build.dir),
  });
}

async function runTests(task: Task, build: TestBuild, profile: string): Promise<string> {
  task.progress('running');
  rmSync(profile, { force: true });
  const ctest = ['ctest', '--test-dir', build.dir, '--output-on-failure', '--verbose'];
  const env = { ...process.env, LLVM_PROFILE_FILE: profile, SDL_VIDEODRIVER: 'dummy' };
  return task.run(ctest, { env });
}

async function exportCoverage(task: Task, build: TestBuild, profile: string): Promise<string> {
  const profdata = join(build.dir, 'tests.profdata');
  await task.run(['llvm-profdata', 'merge', '-sparse', profile, '-o', profdata]);
  return task.run([
    'llvm-cov',
    'export',
    '-format=lcov',
    `-instr-profile=${profdata}`,
    join(build.dir, 'host', TESTS),
    `-object=${join(build.dir, 'host', RUNTIME)}`,
  ]);
}

function doctestSummary(output: string): string {
  return /test cases:[^\n]*/.exec(output)?.[0].replaceAll(/\s+/g, ' ') ?? 'passed';
}

const { values, positionals } = parseArgs({
  allowPositionals: true,
  options: { coverage: { type: 'string' } },
});
const app = loadAppProject(resolve(positionals[0] ?? 'example'));
const reporter = new Reporter({ verbose: process.env.CI === 'true' });
const { reactNative } = app.packages;
const runtimeName = `${reactNative.name}-${reactNative.version}-simulator-${sourcesKey(RUNTIME_DIR, reactNative.dir)}`;
const codegen = join(cacheDir(), 'runtime', runtimeName, 'codegen');
const worktree = createHash('sha256').update(realpathSync(PACKAGE_ROOT)).digest('hex').slice(0, 12);

const hermes = await reporter.step('Codegen', async (task) => {
  await ensureCodegen(reactNative, codegen);
  return ensureHermesHostCompilers(task);
});
const build: TestBuild = {
  dir: join(buildsDir(), 'host-tests', worktree),
  definitions: simulatorDefinitions({
    packages: app.packages,
    codegen,
    hermesCompilers: hermes.importFile,
  }),
  coverage: values.coverage !== undefined,
};
const report =
  values.coverage === undefined ? null : pathInside(values.coverage, [PACKAGE_ROOT, build.dir]);
const profile = join(build.dir, 'tests.profraw');

await reporter.step(
  'Host tests',
  async (task) => {
    await compileTests(task, build);
    return runTests(task, build, profile);
  },
  doctestSummary,
);

if (report !== null) {
  await reporter.step(
    'Coverage',
    async (task) => {
      const lcov = await exportCoverage(task, build, profile);
      const coverage = lcovToSonar(lcov, PACKAGE_ROOT, (path) => path.startsWith('runtime/'));
      mkdirSync(dirname(report), { recursive: true });
      writeFileSync(report, coverage.xml);
      return coverage.files;
    },
    (files) => `${files} files, ${report}`,
  );
}
