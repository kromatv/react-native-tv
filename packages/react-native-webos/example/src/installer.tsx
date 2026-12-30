import { AppInstaller, type InstallOutcome } from '@kromatv/react-native-webos/installer';
import { useState } from 'react';
import { Pressable, StyleSheet, Text, View, useTVEventHandler } from 'react-native';

const SAYS: Readonly<Record<InstallOutcome, string>> = {
  installed: 'It is in the applications menu.',
  addedToSteam: 'It is in your Steam library, under Non-Steam.',
  missingInSteam: 'It is in the applications menu. Steam did not take it.',
  refused: 'It needs your permission.',
  failed: 'It could not be installed.',
};

/** The example's own installer: the window a computer shows before the app is on it. */
export function Installer() {
  const [says, setSays] = useState('Install the example on this computer?');
  const [state, setState] = useState<'asks' | 'installs' | 'done'>('asks');
  const install = async () => {
    setState('installs');
    const outcome = await AppInstaller.install();
    setSays(SAYS[outcome]);
    setState(outcome === 'refused' || outcome === 'failed' ? 'asks' : 'done');
  };
  const choose = () => {
    if (state === 'asks') void install();
    if (state === 'done') AppInstaller.finish('open');
  };
  useTVEventHandler((event) => {
    if (event.eventType === 'select') choose();
  });
  return (
    <View style={styles.window}>
      <Text style={styles.title}>React Native</Text>
      <Text style={styles.says}>{state === 'installs' ? 'Installing' : says}</Text>
      <View style={styles.buttons}>
        {state !== 'installs' && (
          <Choice isFirst label={state === 'asks' ? 'Install' : 'Open'} onPress={choose} />
        )}
        {state === 'asks' && AppInstaller.canOpenOnce && (
          <Choice label="Open once" onPress={() => AppInstaller.finish('openOnce')} />
        )}
        <Choice label="Close" onPress={() => AppInstaller.finish('close')} />
      </View>
    </View>
  );
}

interface ChoiceProps {
  readonly label: string;
  readonly isFirst?: boolean;
  readonly onPress: () => void;
}

function Choice({ label, isFirst = false, onPress }: ChoiceProps) {
  return (
    <Pressable
      onPress={onPress}
      style={({ pressed }) => [styles.button, isFirst && styles.first, pressed && styles.pressed]}
    >
      <Text style={styles.label}>{label}</Text>
    </Pressable>
  );
}

const styles = StyleSheet.create({
  window: { flex: 1, backgroundColor: '#20232a', justifyContent: 'center', padding: 48, gap: 16 },
  title: { color: '#61dafb', fontSize: 40, fontWeight: '700' },
  says: { color: '#ffffff', fontSize: 20 },
  buttons: { flexDirection: 'row', gap: 12, marginTop: 24 },
  button: {
    backgroundColor: '#3a3f4b',
    borderRadius: 10,
    paddingHorizontal: 20,
    paddingVertical: 12,
  },
  first: { backgroundColor: '#087ea4' },
  pressed: { opacity: 0.7 },
  label: { color: '#ffffff', fontSize: 18 },
});
