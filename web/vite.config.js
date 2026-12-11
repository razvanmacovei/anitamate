import { defineConfig } from 'vite';
import preact from '@preact/preset-vite';
import tailwindcss from '@tailwindcss/vite';
import { lingui } from '@lingui/vite-plugin';
import { execSync } from 'node:child_process';

// Same version string as the firmware, so an app web bundle maps to a firmware build.
function bundleVersion() {
  if (process.env.BUNDLE_VERSION) return process.env.BUNDLE_VERSION;
  try {
    return execSync('git describe --tags --dirty --match "v*"', { encoding: 'utf8' }).trim();
  } catch {
    return 'dev';
  }
}

// https://vitejs.dev/config/
export default defineConfig(({ mode }) => ({
  plugins: [
    // The Lingui macro (t, Trans, msg, plural) compiles messages at build time; the plugin compiles .po catalogs on import.
    preact({ babel: { plugins: ['@lingui/babel-plugin-lingui-macro'] } }),
    lingui(),
    tailwindcss(),
    // The native app draws edge-to-edge (layout pads with env(safe-area-inset-*)) and, like a native app, never zooms.
    mode === 'app' && {
      name: 'app-viewport',
      transformIndexHtml: html =>
        html.replace(
          'width=device-width, initial-scale=1.0',
          'width=device-width, initial-scale=1.0, maximum-scale=1, user-scalable=no, viewport-fit=cover',
        ),
    },
  ],

  define: {
    'import.meta.env.BUNDLE_VERSION': JSON.stringify(mode === 'app' ? bundleVersion() : ''),
  },

  build: {
    // App builds go to their own dir so the firmware build's in-place gzip never leaks into the native bundle.
    outDir: mode === 'app' ? 'dist-app' : 'dist',
    // The ESP32 serving this bundle has little RAM and every concurrent HTTP connection costs
    // some, so the app ships as index.html + one JS + one CSS: no code splitting (locale catalogs
    // and dynamic imports are inlined), no per-page CSS, and the two small woff2 fonts and the one
    // png are inlined as data URLs. Hash-only filenames keep every path short for the firmware's
    // asset table.
    cssCodeSplit: false,
    assetsInlineLimit: filePath => /\.(woff2|png)$/.test(filePath) || undefined,
    rolldownOptions: {
      output: {
        codeSplitting: false,
        entryFileNames: 'assets/[hash].js',
        assetFileNames: 'assets/[hash][extname]',
      },
    },
  },

  server: {
    proxy: {
      '/api': {
        target: 'http://localhost:8080',
        changeOrigin: true,
      },
      '/ws': {
        target: 'ws://localhost:8080',
        ws: true,
      },
    },
    watch: {
      usePolling: true,
    },
  },
}));
