#!/usr/bin/env python3
"""Verify the site emitted by the Press generator."""
import os
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
DIST = ROOT / 'dist' / 'client'


class SiteTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.html = (DIST / 'index.html').read_text()
        cls.css = (DIST / 'styles.css').read_text()
        cls.js = (DIST / 'app.js').read_text()
        cls.press = (ROOT / 'pressSRC' / 'main.pressl').read_text()

    def test_all_assets_are_emitted(self):
        for rel in [
            'index.html', '404.html', 'styles.css', 'app.js', 'favicon.svg',
            'fonts/inter-latin.woff2', 'fonts/bricolage-grotesque-latin.woff2',
            'images/avatar.jpg',
        ]:
            self.assertTrue((DIST / rel).is_file(), f'missing {rel}')
        self.assertEqual(self.html, (DIST / '404.html').read_text())

    def test_base_path_matches_build(self):
        base = os.environ.get('PRESS_BASE', '/')
        self.assertIn(f'<base href="{base}">', self.html)

    def test_hero_and_nav_features(self):
        for needle in [
            'id="nav"', 'data-local-time', 'href="#city"', 'id="preloader"',
            'class="hero-name"', 'name-word w0">Jason', 'name-word w1">C',
            'images/avatar.jpg', 'I build the things I',
            'data-stat="repos">10', 'data-stat="commits">437',
            'data-stat="years">2', 'Explore Project Metropolis',
        ]:
            self.assertIn(needle, self.html, needle)

    def test_city_redirect_and_footer(self):
        for needle in [
            'id="city"', 'Project Metropolis', 'id="contact"',
            'Elsewhere', 'GitHub profile', 'All repositories',
            'Scriptura docs', 'Nano Collective', 'data-year',
        ]:
            self.assertIn(needle, self.html, needle)

    def test_client_behaviour(self):
        for needle in [
            'preloaded', 'preloader-count', 'Intl.DateTimeFormat',
            'Europe/London', '15_000', 'scrollIntoView',
            'IntersectionObserver', 'magnetic', 'parallax',
            'github-stats:v1', 'api.github.com', 'jason1015-coder',
            'prefers-reduced-motion',
        ]:
            self.assertIn(needle, self.js, needle)

    def test_design_tokens_and_motion(self):
        for needle in [
            '--color-bg: #0a0c0b', '--color-accent: #58a6ff',
            'Bricolage Grotesque Variable', 'drift-a', 'drift-b',
            'grid-lines', 'grain', 'link-draw', 'corner-shape: squircle',
            'prefers-reduced-motion',
        ]:
            self.assertIn(needle, self.css, needle)

    def test_press_source(self):
        self.assertIn('steal( sitegen @ c', self.press)
        self.assertIn('def(site_data)', self.press)
        self.assertIn('site_begin(', self.press)
        self.assertIn('site_put(', self.press)
        self.assertIn('site_read(', self.press)


if __name__ == '__main__':
    unittest.main()
