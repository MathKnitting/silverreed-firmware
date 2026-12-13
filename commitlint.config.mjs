export default {
  extends: ['@commitlint/config-conventional'],
  // The PlatformIO Dependabot action writes "Bump <package> to <version>"
  // and has no option to change it.
  ignores: [(message) => /^Bump \S+ to \S+/.test(message)],
};
