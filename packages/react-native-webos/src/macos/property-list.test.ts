import { describe, expect, it } from 'vitest';
import { propertyList } from './property-list.ts';

describe('propertyList', () => {
  it('writes each kind of value', () => {
    const written = propertyList({
      text: 'a & b',
      whole: 2,
      part: 0.5,
      on: true,
      list: ['one', { two: false }],
    });

    expect(written).toContain(
      '<plist version="1.0"><dict>' +
        '<key>text</key><string>a &amp; b</string>' +
        '<key>whole</key><integer>2</integer>' +
        '<key>part</key><real>0.5</real>' +
        '<key>on</key><true/>' +
        '<key>list</key><array><string>one</string><dict><key>two</key><false/></dict></array>' +
        '</dict></plist>',
    );
  });
});
