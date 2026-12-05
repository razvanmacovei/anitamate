import { useRoute } from 'preact-iso';
import { ProfilesPage } from '../../ui/profiles/ProfilesPage.jsx';

// /profiles/:id and /profiles/new: the editor (phone), or the list with the editor (desktop).
export function ProfileEdit() {
  const { params } = useRoute();
  return <ProfilesPage editorId={params.id} />;
}
