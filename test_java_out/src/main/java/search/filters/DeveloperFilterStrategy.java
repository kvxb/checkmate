package search.filters;

import users.Developer;

public interface DeveloperFilterStrategy extends FilterStrategy<Developer> {
    /** */
    String getFilterName();
}
