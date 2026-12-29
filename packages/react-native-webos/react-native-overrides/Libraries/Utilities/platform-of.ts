import NativePlatformConstantsAndroid from 'react-native/Libraries/Utilities/NativePlatformConstantsAndroid';
import { selectFor, type PlatformSelectSpec } from './select-for.ts';

type Constants = ReturnType<typeof NativePlatformConstantsAndroid.getConstants>;

let constants: Constants | null = null;

function readConstants(): Constants {
  constants ??= NativePlatformConstantsAndroid.getConstants();
  return constants;
}

/** React Native's `Platform` on `os`, whose runtime answers Android's constants. */
export function platformOf<OS extends string>(os: OS) {
  return {
    OS: os,
    get Version(): number {
      return readConstants().Version;
    },
    get constants(): Constants {
      return readConstants();
    },
    get isTesting(): boolean {
      return __DEV__ && readConstants().isTesting;
    },
    get isDisableAnimations(): boolean {
      return readConstants().isDisableAnimations ?? this.isTesting;
    },
    isTV: true,
    isVision: false,
    select<T>(spec: PlatformSelectSpec<T>): T | undefined {
      return selectFor(os, spec);
    },
  };
}
